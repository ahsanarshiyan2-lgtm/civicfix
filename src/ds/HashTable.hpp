#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <mutex>
#include <utility>
#include <optional>
#include <stdexcept>

/**
 * ============================================================================
 * HAND-WRITTEN HASH TABLE (src/ds/HashTable.hpp)
 * ============================================================================
 * 
 * ALGORITHM & DESIGN OVERVIEW:
 * This is a custom generic Hash Table implemented using Separate Chaining
 * with singly-linked lists to resolve collisions. It dynamically resizes
 * (rehashes) when the load factor exceeds 0.75, ensuring near-constant
 * average lookup, insertion, and deletion performance.
 * 
 * THREAD SAFETY:
 * Thread-safe read/write operations protected by an internal std::mutex to
 * support concurrent requests from multi-threaded HTTP server workers.
 * 
 * ----------------------------------------------------------------------------
 * BIG-O ASYMPTOTIC COMPLEXITY ANALYSIS:
 * 
 * 1. INSERT (insert / put):
 *    - Average Case Time Complexity: O(1)
 *      When keys are distributed uniformly by the hash function, the average
 *      chain length is bounded by the load factor alpha = N / M <= 0.75.
 *    - Worst Case Time Complexity: O(N)
 *      Occurs if every inserted key hashes to the exact same bucket (hash collision attack).
 *    - Amortized Time Complexity: O(1)
 *      When a resize occurs, rehashing takes O(N), but over N insertions this amortizes to O(1).
 * 
 * 2. LOOKUP (find / get):
 *    - Average Case Time Complexity: O(1)
 *      Computing the hash is O(k) for key length k, followed by traversing an average
 *      chain length of alpha / 2 <= 0.375 comparisons.
 *    - Worst Case Time Complexity: O(N)
 *      If all keys occupy a single bucket, search degrades to linear linked list scan.
 * 
 * 3. REMOVAL (remove / erase):
 *    - Average Case Time Complexity: O(1)
 *      Bucket index is computed in O(1); unlinking the node in the chain is O(1) average.
 *    - Worst Case Time Complexity: O(N)
 *      Traversing a single degenerated bucket containing all N elements.
 * 
 * 4. REHASH (resize):
 *    - Time Complexity: O(N + M)
 *      Where N is the number of stored key-value pairs and M is the new capacity.
 *      Allocates M buckets and re-inserts each of the N existing nodes.
 * 
 * 5. SPACE COMPLEXITY:
 *    - Total Space Complexity: O(N + M)
 *      Where M is table capacity (bucket pointers array) and N is the number
 *      of active nodes dynamically allocated on the heap.
 * ============================================================================
 */

namespace ds {

template <typename Key, typename Value, typename Hash = std::hash<Key>>
class HashTable {
public:
    struct Node {
        Key key;
        Value value;
        Node* next;

        Node(const Key& k, const Value& v, Node* n = nullptr)
            : key(k), value(v), next(n) {}
    };

private:
    static constexpr size_t DEFAULT_INITIAL_CAPACITY = 16;
    static constexpr float DEFAULT_MAX_LOAD_FACTOR = 0.75f;

    std::vector<Node*> buckets_;
    size_t size_;
    float max_load_factor_;
    Hash hasher_;
    mutable std::mutex mutex_;

    /**
     * @brief Computes bucket index for a given key.
     * Big-O: O(1) average (or O(k) for string key of length k).
     */
    size_t get_bucket_index(const Key& key, size_t capacity) const {
        return hasher_(key) % capacity;
    }

    /**
     * @brief Internal rehashing implementation (must be called with mutex held).
     * Big-O Time Complexity: O(N + M) where N = current elements, M = new capacity.
     * Big-O Space Complexity: O(M) for the new bucket array.
     */
    void rehash_locked(size_t new_capacity) {
        if (new_capacity < DEFAULT_INITIAL_CAPACITY) {
            new_capacity = DEFAULT_INITIAL_CAPACITY;
        }

        std::vector<Node*> new_buckets(new_capacity, nullptr);

        for (size_t i = 0; i < buckets_.size(); ++i) {
            Node* current = buckets_[i];
            while (current != nullptr) {
                Node* next_node = current->next;
                size_t new_idx = hasher_(current->key) % new_capacity;
                current->next = new_buckets[new_idx];
                new_buckets[new_idx] = current;
                current = next_node;
            }
        }

        buckets_ = std::move(new_buckets);
    }

public:
    explicit HashTable(size_t initial_capacity = DEFAULT_INITIAL_CAPACITY,
                       float max_load_factor = DEFAULT_MAX_LOAD_FACTOR)
        : buckets_(initial_capacity, nullptr),
          size_(0),
          max_load_factor_(max_load_factor) {
        if (initial_capacity == 0) {
            buckets_.resize(DEFAULT_INITIAL_CAPACITY, nullptr);
        }
    }

    ~HashTable() {
        clear();
    }

    // Disable copy to prevent accidental shallow copies of node pointers
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    /**
     * @brief Inserts or updates a key-value pair.
     * 
     * Big-O Time Complexity:
     *   - Average: O(1)
     *   - Worst:   O(N) (hash collision)
     *   - Amortized: O(1) (inclusive of dynamic resizing)
     * Big-O Space Complexity: O(1) per node inserted.
     */
    void insert(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);

        // Check if load factor exceeded -> trigger rehash
        if (static_cast<float>(size_ + 1) / buckets_.size() > max_load_factor_) {
            rehash_locked(buckets_.size() * 2);
        }

        size_t index = get_bucket_index(key, buckets_.size());
        Node* current = buckets_[index];

        // Search if key already exists (update in-place)
        while (current != nullptr) {
            if (current->key == key) {
                current->value = value;
                return;
            }
            current = current->next;
        }

        // Key not found: prepend new node at head of bucket chain
        Node* new_node = new Node(key, value, buckets_[index]);
        buckets_[index] = new_node;
        ++size_;
    }

    /**
     * @brief Finds the value associated with key.
     * 
     * Big-O Time Complexity:
     *   - Average: O(1)
     *   - Worst:   O(N)
     * 
     * @return true if key found and copies value into out_value; false otherwise.
     */
    bool find(const Key& key, Value& out_value) const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (buckets_.empty()) return false;

        size_t index = get_bucket_index(key, buckets_.size());
        Node* current = buckets_[index];

        while (current != nullptr) {
            if (current->key == key) {
                out_value = current->value;
                return true;
            }
            current = current->next;
        }

        return false;
    }

    /**
     * @brief Checks if a key exists in the table.
     * 
     * Big-O Time Complexity:
     *   - Average: O(1)
     *   - Worst:   O(N)
     */
    bool contains(const Key& key) const {
        Value temp;
        return find(key, temp);
    }

    /**
     * @brief Removes a key and its associated value.
     * 
     * Big-O Time Complexity:
     *   - Average: O(1)
     *   - Worst:   O(N)
     * 
     * @return true if key was found and removed, false if key did not exist.
     */
    bool remove(const Key& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (buckets_.empty()) return false;

        size_t index = get_bucket_index(key, buckets_.size());
        Node* current = buckets_[index];
        Node* prev = nullptr;

        while (current != nullptr) {
            if (current->key == key) {
                if (prev == nullptr) {
                    buckets_[index] = current->next;
                } else {
                    prev->next = current->next;
                }
                delete current;
                --size_;
                return true;
            }
            prev = current;
            current = current->next;
        }

        return false;
    }

    /**
     * @brief Clears all elements from the hash table.
     * Big-O Time Complexity: O(N + M)
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        for (size_t i = 0; i < buckets_.size(); ++i) {
            Node* current = buckets_[i];
            while (current != nullptr) {
                Node* next_node = current->next;
                delete current;
                current = next_node;
            }
            buckets_[i] = nullptr;
        }
        size_ = 0;
    }

    /**
     * @brief Returns current number of elements.
     * Big-O: O(1)
     */
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return size_;
    }

    /**
     * @brief Returns current bucket capacity.
     * Big-O: O(1)
     */
    size_t bucket_count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return buckets_.size();
    }

    /**
     * @brief Computes current load factor (size / bucket_count).
     * Big-O: O(1)
     */
    float load_factor() const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (buckets_.empty()) return 0.0f;
        return static_cast<float>(size_) / buckets_.size();
    }
};

} // namespace ds
