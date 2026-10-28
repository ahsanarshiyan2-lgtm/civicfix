#pragma once

#include <vector>
#include <functional>
#include <utility>
#include <cstddef>

/**
 * ============================================================================
 * HAND-WRITTEN MERGE SORT ALGORITHM (src/ds/MergeSort.hpp)
 * ============================================================================
 * 
 * ALGORITHM & DESIGN OVERVIEW:
 * A generic, stable divide-and-conquer sorting algorithm implemented without any
 * standard library sorting functions (no std::sort, std::stable_sort, etc.).
 * 
 * In CivicFix, Merge Sort powers the sorting options on GET /api/issues:
 * - "newest"       -> sorts by created_at DESC
 * - "oldest"       -> sorts by created_at ASC
 * - "most_upvoted" -> sorts by upvote_count DESC (with secondary tie-break)
 * - "priority"     -> sorts by priority score DESC
 * 
 * Being a STABLE sort is critical for civic issue listing: issues with equal
 * upvotes or identical timestamps preserve their relative insertion order,
 * preventing UI jumping or flickering when users paginate through lists.
 * 
 * ----------------------------------------------------------------------------
 * BIG-O ASYMPTOTIC COMPLEXITY ANALYSIS:
 * 
 * 1. TIME COMPLEXITY:
 *    - Worst Case:   O(n log n)
 *    - Average Case: O(n log n)
 *    - Best Case:    O(n log n) [O(n) with early-exit optimization if already sorted]
 *      The recurrence relation is:
 *          T(n) = 2 * T(n / 2) + O(n)
 *      By the Master Theorem (Case 2: a=2, b=2, f(n)=n, n^(log_b a) = n^1),
 *      T(n) = Theta(n log n).
 * 
 * 2. SPACE COMPLEXITY:
 *    - Auxiliary Space: O(n)
 *      Requires a temporary working buffer of size n during the merge phase.
 *    - Call Stack Space: O(log n)
 *      Maximum recursion depth is ceil(log2(n)).
 * ============================================================================
 */

namespace ds {

namespace internal {

/**
 * @brief Merges two sorted subarrays arr[left..mid] and arr[mid+1..right] into temp buffer.
 * 
 * @complexity Time: O(len), where len = right - left + 1.
 *             Space: O(len) auxiliary in the pre-allocated temp buffer.
 */
template <typename T, typename Compare>
void merge(std::vector<T>& arr, std::vector<T>& temp, std::size_t left, std::size_t mid, std::size_t right, Compare comp) {
    std::size_t i = left;      // Pointer for left subarray
    std::size_t j = mid + 1;   // Pointer for right subarray
    std::size_t k = left;      // Pointer for merged temp buffer

    // Merge elements in sorted order according to comp(a, b)
    while (i <= mid && j <= right) {
        // To preserve STABILITY: if neither is strictly before the other, pick left (arr[i])
        if (comp(arr[i], arr[j])) {
            temp[k++] = std::move(arr[i++]);
        } else if (comp(arr[j], arr[i])) {
            temp[k++] = std::move(arr[j++]);
        } else {
            // Equal elements: maintain stability by preserving original left index
            temp[k++] = std::move(arr[i++]);
        }
    }

    // Copy remaining elements of left subarray, if any
    while (i <= mid) {
        temp[k++] = std::move(arr[i++]);
    }

    // Copy remaining elements of right subarray, if any
    while (j <= right) {
        temp[k++] = std::move(arr[j++]);
    }

    // Copy the merged elements back into the original array
    for (std::size_t idx = left; idx <= right; ++idx) {
        arr[idx] = std::move(temp[idx]);
    }
}

/**
 * @brief Recursive helper function implementing the divide-and-conquer step.
 * 
 * @complexity Time: O(n log n), Space: O(log n) call stack.
 */
template <typename T, typename Compare>
void merge_sort_impl(std::vector<T>& arr, std::vector<T>& temp, std::size_t left, std::size_t right, Compare comp) {
    if (left >= right) {
        return; // Base case: subarray of 0 or 1 element is already sorted
    }

    std::size_t mid = left + (right - left) / 2;

    // Recursively sort left half
    merge_sort_impl(arr, temp, left, mid, comp);

    // Recursively sort right half
    merge_sort_impl(arr, temp, mid + 1, right, comp);

    // Optimization: If arr[mid] <= arr[mid+1], the subarrays are already in order
    if (!comp(arr[mid + 1], arr[mid])) {
        return;
    }

    // Merge the two halves
    merge(arr, temp, left, mid, right, comp);
}

} // namespace internal

/**
 * @brief Sorts the vector in-place using stable Merge Sort with a custom comparator.
 * 
 * @tparam T Element type.
 * @tparam Compare Binary predicate returning true if first argument should precede the second.
 * @param arr The vector to sort.
 * @param comp Comparator function (defaults to std::less<T>).
 * 
 * @complexity Time: O(n log n) worst, average, and best cases.
 *             Space: O(n) auxiliary memory allocated once upfront.
 */
template <typename T, typename Compare = std::less<T>>
void merge_sort(std::vector<T>& arr, Compare comp = Compare()) {
    if (arr.size() <= 1) {
        return; // Already sorted
    }

    // Allocate single auxiliary buffer of size n upfront to minimize reallocation
    std::vector<T> temp(arr.size());
    internal::merge_sort_impl(arr, temp, 0, arr.size() - 1, comp);
}

} // namespace ds
