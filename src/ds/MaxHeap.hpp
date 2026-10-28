#pragma once

#include <vector>
#include <functional>
#include <utility>
#include <stdexcept>
#include <cstddef>
#include <mutex>

/**
 * ============================================================================
 * HAND-WRITTEN BINARY MAX-HEAP (src/ds/MaxHeap.hpp)
 * ============================================================================
 * 
 * ALGORITHM & DESIGN OVERVIEW:
 * A custom generic Binary Max-Heap stored as a contiguous array (std::vector).
 * In CivicFix, this powers the "Needs Attention" priority list, where each issue
 * is assigned a priority score:
 *     score = (upvotes * 2) + days_open
 * Fixed issues are omitted.
 * 
 * Heap structure invariant:
 * For every node at index i:
 *   - Parent:      (i - 1) / 2
 *   - Left Child:  2 * i + 1
 *   - Right Child: 2 * i + 2
 *   - Max-Heap Property: heap[parent] >= heap[child]
 * 
 * ----------------------------------------------------------------------------
 * BIG-O ASYMPTOTIC COMPLEXITY ANALYSIS:
 * 
 * 1. BUILD HEAP (heapify / build_heap):
 *    - Time Complexity: O(n)
 *      Floyd's bottom-up build-heap algorithm starts at index (n/2 - 1) down to 0,
 *      sifting down. The mathematical summation:
 *          sum_{h=0}^{floor(log n)} (n / 2^(h+1)) * O(h) = O(n)
 *    - Space Complexity: O(1) auxiliary (in-place rearrangement).
 * 
 * 2. EXTRACT MAX (pop / extract_max):
 *    - Time Complexity: O(log n)
 *      Root is swapped with the last element (O(1)), removed from array (O(1)),
 *      and the new root is sifted down the tree height <= log2(n) times.
 *    - Space Complexity: O(1) auxiliary.
 * 
 * 3. INSERT (push):
 *    - Time Complexity: O(log n) worst/average, O(1) best (amortized O(1) array push)
 *      Element appended at the end, sifted up towards root.
 *    - Space Complexity: O(1) auxiliary.
 * 
 * 4. PEEK (top):
 *    - Time Complexity: O(1)
 *      Direct access to root element at index 0.
 * 
 * 5. EXTRACT TOP K:
 *    - Time Complexity: O(n + k log n)
 *      Building the heap takes O(n). Extracting k maximums takes k * O(log n).
 *      For small k (e.g. k = 6 or 10), this is significantly faster than
 *      sorting the entire list O(n log n).
 * ============================================================================
 */

namespace ds {

template <typename T, typename Compare = std::less<T>>
class MaxHeap {
private:
    std::vector<T> data_;
    Compare comp_; // Returns true if a < b (meaning b has higher priority)
    mutable std::mutex mutex_;

    /**
     * @brief Sifts down the element at index `idx` to restore the heap property.
     * Big-O Time Complexity: O(log n) - traverses at most tree height.
     */
    void sift_down(size_t idx, size_t heap_size) {
        while (true) {
            size_t left = 2 * idx + 1;
            size_t right = 2 * idx + 2;
            size_t largest = idx;

            // Compare left child
            if (left < heap_size && comp_(data_[largest], data_[left])) {
                largest = left;
            }

            // Compare right child
            if (right < heap_size && comp_(data_[largest], data_[right])) {
                largest = right;
            }

            // If largest is not current node, swap and continue down
            if (largest != idx) {
                std::swap(data_[idx], data_[largest]);
                idx = largest;
            } else {
                break;
            }
        }
    }

    /**
     * @brief Sifts up the element at index `idx` to restore the heap property.
     * Big-O Time Complexity: O(log n) - traverses at most tree height.
     */
    void sift_up(size_t idx) {
        while (idx > 0) {
            size_t parent = (idx - 1) / 2;
            if (comp_(data_[parent], data_[idx])) {
                std::swap(data_[parent], data_[idx]);
                idx = parent;
            } else {
                break;
            }
        }
    }

public:
    MaxHeap() : comp_(Compare()) {}
    explicit MaxHeap(const Compare& comp) : comp_(comp) {}

    /**
     * @brief Builds a Max-Heap from an existing vector of items.
     * Big-O Time Complexity: O(n) Floyd's heap construction algorithm.
     */
    explicit MaxHeap(std::vector<T> items, const Compare& comp = Compare())
        : data_(std::move(items)), comp_(comp) {
        build_heap();
    }

    /**
     * @brief Re-establishes the heap property for the entire underlying vector.
     * Big-O Time Complexity: O(n).
     */
    void build_heap() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (data_.empty()) return;
        // Start from last non-leaf node down to root
        for (int64_t i = static_cast<int64_t>(data_.size() / 2) - 1; i >= 0; --i) {
            sift_down(static_cast<size_t>(i), data_.size());
        }
    }

    /**
     * @brief Replaces heap contents with new items and builds heap in O(n).
     * Big-O Time Complexity: O(n).
     */
    void load(std::vector<T> items) {
        std::lock_guard<std::mutex> lock(mutex_);
        data_ = std::move(items);
        if (data_.empty()) return;
        for (int64_t i = static_cast<int64_t>(data_.size() / 2) - 1; i >= 0; --i) {
            sift_down(static_cast<size_t>(i), data_.size());
        }
    }

    /**
     * @brief Inserts a new element into the heap.
     * Big-O Time Complexity: O(log n).
     */
    void push(const T& val) {
        std::lock_guard<std::mutex> lock(mutex_);
        data_.push_back(val);
        sift_up(data_.size() - 1);
    }

    /**
     * @brief Accesses the maximum element at the root.
     * Big-O Time Complexity: O(1).
     */
    const T& top() const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (data_.empty()) {
            throw std::runtime_error("Cannot call top() on an empty MaxHeap");
        }
        return data_[0];
    }

    /**
     * @brief Removes the maximum element from the root.
     * Big-O Time Complexity: O(log n).
     */
    void pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (data_.empty()) {
            throw std::runtime_error("Cannot call pop() on an empty MaxHeap");
        }
        std::swap(data_[0], data_.back());
        data_.pop_back();
        if (!data_.empty()) {
            sift_down(0, data_.size());
        }
    }

    /**
     * @brief Extracts and returns the maximum element.
     * Big-O Time Complexity: O(log n).
     */
    T extract_max() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (data_.empty()) {
            throw std::runtime_error("Cannot call extract_max() on an empty MaxHeap");
        }
        T max_val = data_[0];
        std::swap(data_[0], data_.back());
        data_.pop_back();
        if (!data_.empty()) {
            sift_down(0, data_.size());
        }
        return max_val;
    }

    /**
     * @brief Extracts up to k elements in strictly descending priority order.
     * Does NOT destroy original heap contents (operates on a copy).
     * 
     * Big-O Time Complexity: O(n + k log n).
     * Big-O Space Complexity: O(n) for copy.
     */
    std::vector<T> extract_top_k(size_t k) const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (data_.empty() || k == 0) {
            return {};
        }

        // Work on a local copy to preserve the standing heap
        std::vector<T> clone = data_;
        size_t current_heap_size = clone.size();
        size_t num_extract = (k < current_heap_size) ? k : current_heap_size;
        std::vector<T> result;
        result.reserve(num_extract);

        // Helper sift down on local clone
        auto clone_sift_down = [&](size_t idx, size_t size) {
            while (true) {
                size_t left = 2 * idx + 1;
                size_t right = 2 * idx + 2;
                size_t largest = idx;

                if (left < size && comp_(clone[largest], clone[left])) {
                    largest = left;
                }
                if (right < size && comp_(clone[largest], clone[right])) {
                    largest = right;
                }

                if (largest != idx) {
                    std::swap(clone[idx], clone[largest]);
                    idx = largest;
                } else {
                    break;
                }
            }
        };

        for (size_t i = 0; i < num_extract; ++i) {
            result.push_back(clone[0]);
            std::swap(clone[0], clone[current_heap_size - 1]);
            --current_heap_size;
            if (current_heap_size > 0) {
                clone_sift_down(0, current_heap_size);
            }
        }

        return result;
    }

    /**
     * @brief Returns current number of elements in the heap.
     * Big-O Time Complexity: O(1).
     */
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return data_.size();
    }

    /**
     * @brief Checks if heap is empty.
     * Big-O Time Complexity: O(1).
     */
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return data_.empty();
    }

    /**
     * @brief Clears all elements.
     * Big-O Time Complexity: O(1).
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        data_.clear();
    }
};

} // namespace ds
