#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <memory>

/**
 * ============================================================================
 * HAND-WRITTEN QUEUE (FIFO) DATA STRUCTURE (src/ds/Queue.hpp)
 * ============================================================================
 * 
 * ALGORITHM & DESIGN OVERVIEW:
 * A custom First-In-First-Out (FIFO) queue implemented as a singly-linked list
 * with head and tail pointers. Elements are enqueued at the tail and dequeued
 * from the head, guaranteeing strict O(1) time complexity for both operations
 * without dynamic array resizing or circular buffer reallocation overhead.
 * 
 * In CivicFix, this Queue is used for:
 * 1. Breadth-First Search (BFS) prefix traversal across the Trie nodes to return
 *    the most relevant autocomplete suggestions in level/rank order.
 * 2. Range query traversal in the Quadtree to inspect spatial partitions.
 * 3. Processing background tasks and issue notification queues.
 * 
 * ----------------------------------------------------------------------------
 * BIG-O ASYMPTOTIC COMPLEXITY ANALYSIS:
 * 
 * 1. ENQUEUE (push):
 *    - Time Complexity: O(1)
 *      Creates a new Node and attaches it to `tail->next`, updating `tail`.
 *    - Space Complexity: O(1) auxiliary per item.
 * 
 * 2. DEQUEUE (pop):
 *    - Time Complexity: O(1)
 *      Advances `head` to `head->next` and deallocates the old head node.
 *    - Space Complexity: O(1) auxiliary.
 * 
 * 3. FRONT / PEEK:
 *    - Time Complexity: O(1)
 *      Directly accesses the data stored in `head`.
 * 
 * 4. IS_EMPTY / SIZE:
 *    - Time Complexity: O(1)
 *      Maintains an explicit `size_` counter incremented on enqueue and
 *      decremented on dequeue.
 * 
 * 5. CLEAR:
 *    - Time Complexity: O(n)
 *      Iteratively frees all linked nodes until the queue is empty.
 * ============================================================================
 */

namespace ds {

template <typename T>
class Queue {
private:
    struct Node {
        T data;
        Node* next;

        Node(const T& val) : data(val), next(nullptr) {}
        Node(T&& val) : data(std::move(val)), next(nullptr) {}
    };

    Node* head_{nullptr};
    Node* tail_{nullptr};
    std::size_t size_{0};

public:
    Queue() = default;

    ~Queue() {
        clear();
    }

    // Disable copy semantics to prevent shallow pointer duplication
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    // Enable move semantics
    Queue(Queue&& other) noexcept 
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    Queue& operator=(Queue&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    /**
     * @brief Enqueues an element at the rear of the queue.
     * @complexity Time: O(1), Space: O(1)
     */
    void enqueue(const T& value) {
        Node* newNode = new Node(value);
        if (empty()) {
            head_ = tail_ = newNode;
        } else {
            tail_->next = newNode;
            tail_ = newNode;
        }
        ++size_;
    }

    /**
     * @brief Enqueues an element by move semantics at the rear of the queue.
     * @complexity Time: O(1), Space: O(1)
     */
    void enqueue(T&& value) {
        Node* newNode = new Node(std::move(value));
        if (empty()) {
            head_ = tail_ = newNode;
        } else {
            tail_->next = newNode;
            tail_ = newNode;
        }
        ++size_;
    }

    /**
     * @brief Removes the element at the front of the queue.
     * @throws std::runtime_error if the queue is empty.
     * @complexity Time: O(1), Space: O(1)
     */
    void dequeue() {
        if (empty()) {
            throw std::runtime_error("Queue underflow: Cannot dequeue from an empty queue.");
        }
        Node* temp = head_;
        head_ = head_->next;
        if (head_ == nullptr) {
            tail_ = nullptr;
        }
        delete temp;
        --size_;
    }

    /**
     * @brief Removes the element at the front and returns it by value.
     * @throws std::runtime_error if the queue is empty.
     * @complexity Time: O(1), Space: O(1)
     */
    T pop() {
        if (empty()) {
            throw std::runtime_error("Queue underflow: Cannot pop from an empty queue.");
        }
        Node* temp = head_;
        T result = std::move(temp->data);
        head_ = head_->next;
        if (head_ == nullptr) {
            tail_ = nullptr;
        }
        delete temp;
        --size_;
        return result;
    }

    /**
     * @brief Returns a reference to the front element.
     * @throws std::runtime_error if the queue is empty.
     * @complexity Time: O(1)
     */
    T& front() {
        if (empty()) {
            throw std::runtime_error("Queue is empty: Cannot peek at front element.");
        }
        return head_->data;
    }

    const T& front() const {
        if (empty()) {
            throw std::runtime_error("Queue is empty: Cannot peek at front element.");
        }
        return head_->data;
    }

    /**
     * @brief Returns true if the queue contains no elements.
     * @complexity Time: O(1)
     */
    [[nodiscard]] bool empty() const noexcept {
        return head_ == nullptr;
    }

    /**
     * @brief Returns the number of elements in the queue.
     * @complexity Time: O(1)
     */
    [[nodiscard]] std::size_t size() const noexcept {
        return size_;
    }

    /**
     * @brief Clears all elements from the queue.
     * @complexity Time: O(n), Space: O(1)
     */
    void clear() noexcept {
        while (head_ != nullptr) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }
};

} // namespace ds
