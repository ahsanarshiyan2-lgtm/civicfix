#pragma once

#include <string>
#include <vector>
#include <memory>
#include <algorithm>
#include <cctype>
#include <mutex>
#include "Queue.hpp"

/**
 * ============================================================================
 * HAND-WRITTEN TRIE (PREFIX TREE) FOR AUTOCOMPLETE (src/ds/Trie.hpp)
 * ============================================================================
 * 
 * ALGORITHM & DESIGN OVERVIEW:
 * A custom multi-way Prefix Tree (Trie) where each node represents a character
 * transition. Unlike generic binary trees or hash tables, Tries allow instant
 * O(L) prefix searching and auto-completion without scanning through every item.
 * 
 * In CivicFix, the Trie powers the search suggestion endpoint:
 *     GET /api/search/suggest?q=poth
 * Returning up to 8 live autocomplete suggestions (titles, categories, keywords,
 * and ticket numbers CF-xxxx).
 * 
 * Features:
 * - Direct indexing with ASCII array of 128 child pointers (O(1) transition,
 *   strictly no std::map or std::unordered_map).
 * - Stores multiple payload items (IssueSuggestion: id, ticket, text, category)
 *   associated with each terminal node.
 * - BFS-based autocomplete suggestion collector (using our hand-written ds::Queue)
 *   to naturally surface closest / most relevant matches first.
 * - Thread-safe operations via std::mutex to allow real-time updates when new
 *   reports are submitted.
 * 
 * ----------------------------------------------------------------------------
 * BIG-O ASYMPTOTIC COMPLEXITY ANALYSIS:
 * 
 * Let L = length of the string / prefix,
 * Let Sigma = alphabet size (128 for full ASCII),
 * Let K = number of suggestions collected (bounded by max_results <= 8).
 * 
 * 1. INSERT (insert):
 *    - Time Complexity: O(L)
 *      Follows or creates one node per character in the key.
 *    - Space Complexity: O(L * Sigma) worst case if creating entirely new branches.
 * 
 * 2. SEARCH (exact match):
 *    - Time Complexity: O(L)
 *      Traverses down L child pointers. Returns true if terminal.
 *    - Space Complexity: O(1) auxiliary.
 * 
 * 3. STARTS_WITH (prefix check):
 *    - Time Complexity: O(L)
 *      Traverses L child pointers; checks if prefix exists in the Trie.
 *    - Space Complexity: O(1) auxiliary.
 * 
 * 4. GET_SUGGESTIONS (prefix autocomplete):
 *    - Time Complexity: O(L + V)
 *      Traversing to the prefix root node takes O(L).
 *      A Breadth-First Search (BFS) using ds::Queue visits V nodes until
 *      `max_results` (e.g. 8) terminal suggestions are gathered.
 *      Since max_results is a small constant (8), V is bounded and the operation
 *      executes in fractions of a millisecond.
 *    - Space Complexity: O(V) auxiliary for the BFS queue.
 * 
 * 5. REMOVE:
 *    - Time Complexity: O(L)
 *      Locates the terminal node and unmarks or removes payload for the given ID.
 * ============================================================================
 */

namespace ds {

struct SuggestionItem {
    int id{0};
    std::string ticket;
    std::string text;
    std::string category;

    bool operator==(const SuggestionItem& other) const {
        return id == other.id && text == other.text;
    }
};

class Trie {
public:
    static constexpr std::size_t ALPHABET_SIZE = 128;

private:
    struct TrieNode {
        TrieNode* children[ALPHABET_SIZE]{nullptr};
        bool is_terminal{false};
        std::vector<SuggestionItem> items; // Items ending at this node

        TrieNode() = default;

        ~TrieNode() {
            for (std::size_t i = 0; i < ALPHABET_SIZE; ++i) {
                if (children[i] != nullptr) {
                    delete children[i];
                    children[i] = nullptr;
                }
            }
        }
    };

    TrieNode* root_{nullptr};
    std::size_t word_count_{0};
    mutable std::mutex mutex_;

    // Helper: Normalize string to lowercase
    static std::string normalize(const std::string& str) {
        std::string result;
        result.reserve(str.size());
        for (char c : str) {
            auto uc = static_cast<unsigned char>(c);
            if (uc < 128) {
                result.push_back(static_cast<char>(std::tolower(uc)));
            }
        }
        return result;
    }

public:
    Trie() : root_(new TrieNode()) {}

    ~Trie() {
        delete root_;
    }

    // Non-copyable
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    /**
     * @brief Inserts a phrase/keyword with associated issue metadata into the Trie.
     * @complexity Time: O(L), Space: O(L * Sigma) worst case
     */
    void insert(const std::string& key, const SuggestionItem& item) {
        std::string norm = normalize(key);
        if (norm.empty()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        TrieNode* curr = root_;
        for (char c : norm) {
            auto idx = static_cast<unsigned char>(c);
            if (idx >= ALPHABET_SIZE) continue;

            if (curr->children[idx] == nullptr) {
                curr->children[idx] = new TrieNode();
            }
            curr = curr->children[idx];
        }

        if (!curr->is_terminal) {
            curr->is_terminal = true;
            ++word_count_;
        }

        // Avoid duplicate items for the same issue ID
        bool found = false;
        for (const auto& existing : curr->items) {
            if (existing.id == item.id) {
                found = true;
                break;
            }
        }
        if (!found) {
            curr->items.push_back(item);
        }
    }

    /**
     * @brief Checks if an exact keyword exists in the Trie.
     * @complexity Time: O(L), Space: O(1)
     */
    bool search(const std::string& key) const {
        std::string norm = normalize(key);
        if (norm.empty()) return false;

        std::lock_guard<std::mutex> lock(mutex_);
        TrieNode* curr = root_;
        for (char c : norm) {
            auto idx = static_cast<unsigned char>(c);
            if (idx >= ALPHABET_SIZE || curr->children[idx] == nullptr) {
                return false;
            }
            curr = curr->children[idx];
        }
        return curr != nullptr && curr->is_terminal;
    }

    /**
     * @brief Checks if any inserted keyword begins with the given prefix.
     * @complexity Time: O(L), Space: O(1)
     */
    bool starts_with(const std::string& prefix) const {
        std::string norm = normalize(prefix);
        if (norm.empty()) return true;

        std::lock_guard<std::mutex> lock(mutex_);
        TrieNode* curr = root_;
        for (char c : norm) {
            auto idx = static_cast<unsigned char>(c);
            if (idx >= ALPHABET_SIZE || curr->children[idx] == nullptr) {
                return false;
            }
            curr = curr->children[idx];
        }
        return true;
    }

    /**
     * @brief Retrieves up to max_results autocomplete suggestions matching the prefix.
     * Uses Breadth-First Search (ds::Queue) starting from the prefix node to return
     * the shortest/closest matches first.
     * 
     * @complexity Time: O(L + V), Space: O(V) auxiliary in BFS queue
     */
    std::vector<SuggestionItem> get_suggestions(const std::string& prefix, std::size_t max_results = 8) const {
        std::vector<SuggestionItem> results;
        std::string norm = normalize(prefix);

        std::lock_guard<std::mutex> lock(mutex_);

        // Step 1: Navigate to the end of prefix in O(L) time
        TrieNode* curr = root_;
        for (char c : norm) {
            auto idx = static_cast<unsigned char>(c);
            if (idx >= ALPHABET_SIZE || curr->children[idx] == nullptr) {
                return results; // Prefix not found
            }
            curr = curr->children[idx];
        }

        // Step 2: BFS traversal using hand-written ds::Queue to collect suggestions
        ds::Queue<TrieNode*> queue;
        queue.enqueue(curr);

        while (!queue.empty() && results.size() < max_results) {
            TrieNode* node = queue.pop();

            if (node->is_terminal) {
                for (const auto& item : node->items) {
                    // Check if already in results
                    bool already_in = false;
                    for (const auto& r : results) {
                        if (r.id == item.id && r.text == item.text) {
                            already_in = true;
                            break;
                        }
                    }
                    if (!already_in) {
                        results.push_back(item);
                        if (results.size() >= max_results) break;
                    }
                }
            }

            if (results.size() >= max_results) break;

            // Enqueue all existing children (A-Z, 0-9, etc.)
            for (std::size_t i = 0; i < ALPHABET_SIZE; ++i) {
                if (node->children[i] != nullptr) {
                    queue.enqueue(node->children[i]);
                }
            }
        }

        return results;
    }

    /**
     * @brief Removes all suggestion items associated with a given issue ID.
     * Traverses the Trie using BFS (via hand-written ds::Queue) and purges matching items.
     * If a terminal node's items vector becomes empty, is_terminal is set to false.
     * @complexity Time: O(N) where N is total nodes in the trie, Space: O(W) queue width
     */
    void remove_by_id(int issue_id) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!root_) return;

        ds::Queue<TrieNode*> queue;
        queue.enqueue(root_);

        while (!queue.empty()) {
            TrieNode* node = queue.pop();

            if (node->is_terminal) {
                auto& items = node->items;
                items.erase(std::remove_if(items.begin(), items.end(),
                    [issue_id](const SuggestionItem& item) { return item.id == issue_id; }),
                    items.end());

                if (items.empty()) {
                    node->is_terminal = false;
                    if (word_count_ > 0) --word_count_;
                }
            }

            for (std::size_t i = 0; i < ALPHABET_SIZE; ++i) {
                if (node->children[i] != nullptr) {
                    queue.enqueue(node->children[i]);
                }
            }
        }
    }

    /**
     * @brief Clears all entries from the Trie.
     * @complexity Time: O(N) where N is total nodes in the tree
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        delete root_;
        root_ = new TrieNode();
        word_count_ = 0;
    }

    /**
     * @brief Returns total distinct words/phrases indexed in the Trie.
     * @complexity Time: O(1)
     */
    std::size_t size() const noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        return word_count_;
    }
};

} // namespace ds
