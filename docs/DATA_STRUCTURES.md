# CivicFix &bull; Advanced Data Structures (ADS) Technical Guide

> **Academic Course Reference**: ADS (Advanced Data Structures) in C++17  
> **Repository Implementation**: All structures hand-written in `src/ds/` with zero reliance on standard library container sorting or associative trees (`std::map`, `std::unordered_map`, `std::priority_queue`, and `std::sort` are strictly forbidden inside `src/ds/`).

---

## Executive Summary & ADS Blueprint

CivicFix is designed as a university capstone demonstrating how custom-built memory data structures outperform naive database queries and standard sequential scans in a high-concurrency civic infrastructure application.

| Data Structure | Source File | Project Application | Primary Operations | Big-O Time | Space Complexity |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Max-Heap** | [`src/ds/MaxHeap.hpp`](file:///d:/project%200.1/src/ds/MaxHeap.hpp) | Top priority issues ranking (`GET /api/issues/top`) | `build_heap`<br>`extract_max`<br>`extract_top_k` | $O(n)$<br>$O(\log n)$<br>$O(n + k \log n)$ | $O(1)$ auxiliary |
| **2D Quadtree** | [`src/ds/Quadtree.hpp`](file:///d:/project%200.1/src/ds/Quadtree.hpp) | 100m duplicate radius detection & map viewport queries (`GET /api/issues/nearby`, `GET /api/issues/map`) | `insert`<br>`query_range`<br>`query_radius` | $O(\log n)$ avg<br>$O(k + \log n)$<br>$O(k + \log n)$ | $O(n)$ |
| **Trie (Prefix Tree)** | [`src/ds/Trie.hpp`](file:///d:/project%200.1/src/ds/Trie.hpp) | Real-time autocomplete suggestions (`GET /api/search/suggest`) | `insert`<br>`search`<br>`get_suggestions` | $O(L)$<br>$O(L)$<br>$O(L + V)$ | $O(\Sigma \cdot L \cdot N)$ |
| **Merge Sort** | [`src/ds/MergeSort.hpp`](file:///d:/project%200.1/src/ds/MergeSort.hpp) | Multi-criteria stable issue sorting (`GET /api/issues`) | `merge_sort`<br>`merge` | $O(n \log n)$<br>$O(n)$ | $O(n)$ auxiliary |
| **Queue (FIFO)** | [`src/ds/Queue.hpp`](file:///d:/project%200.1/src/ds/Queue.hpp) | Breadth-First Search (BFS) prefix traversal across Trie nodes | `enqueue`<br>`dequeue`<br>`front` | $O(1)$<br>$O(1)$<br>$O(1)$ | $O(1)$ per node |
| **Hash Table** | [`src/ds/HashTable.hpp`](file:///d:/project%200.1/src/ds/HashTable.hpp) | O(1) session authentication & email deduplication | `insert`<br>`find`<br>`remove` | $O(1)$ avg<br>$O(1)$ avg<br>$O(1)$ avg | $O(n)$ |

---

## 1. Binary Max-Heap (`MaxHeap.hpp`)

### 1.1 What It Is
A complete binary tree stored compactly in a contiguous array (`std::vector<T>`) where every parent node satisfies the Max-Heap property:
$$\text{heap}[\text{parent}] \ge \text{heap}[\text{child}]$$
For any element at index $i$:
- $\text{Parent}(i) = \lfloor (i - 1) / 2 \rfloor$
- $\text{LeftChild}(i) = 2i + 1$
- $\text{RightChild}(i) = 2i + 2$

### 1.2 Where It Is Used in CivicFix
In `GET /api/issues/top`, the homepage "Needs Attention" list demands the most critical civic problems requiring municipal intervention.
Each non-fixed issue is assigned a priority score:
$$\text{Score} = (\text{Upvotes} \times 2) + \text{DaysOpen}$$
Fixed issues are omitted. The server loads all candidate issues into the heap, invokes Floyd's bottom-up $O(n)$ heap construction, and extracts the top $k$ items ($k=6$ or $k=10$).

### 1.3 Asymptotic Complexity Analysis
- **Build Heap (`build_heap` / `load`)**: $O(n)$  
  *Proof*: Starting at index $\lfloor n/2 \rfloor - 1$ down to $0$, sifting down at height $h$.  
  $$\sum_{h=0}^{\lfloor \log_2 n \rfloor} \frac{n}{2^{h+1}} \cdot O(h) = O(n)$$
- **Extract Max (`extract_max`)**: $O(\log n)$  
  Swaps root with the last leaf and sifts down.
- **Push (`push`)**: $O(\log n)$  
  Appends to vector and sifts up towards the root.
- **Extract Top K (`extract_top_k`)**: $O(n + k \log n)$  
  Extracting $k$ maximums without sorting all $n$ elements. For $k \ll n$, this strictly beats sorting $O(n \log n)$.

### 1.4 Code Example
```cpp
#include "ds/MaxHeap.hpp"

struct HeapItem {
    int issue_id;
    double priority_score;
    bool operator<(const HeapItem& o) const { return priority_score < o.priority_score; }
};

ds::MaxHeap<HeapItem> heap;
heap.load(candidate_issues); // O(n) Floyd heapify
auto top_issues = heap.extract_top_k(6); // O(k log n)
```

### 1.5 Rationale
Rather than running full table sorts in SQLite on every homepage hit, in-memory heap extraction achieves minimal latency and avoids database lock contention.

---

## 2. 2D Spatial Quadtree (`Quadtree.hpp`)

### 2.1 What It Is
A hierarchical 2D spatial partitioning tree where each internal node splits its coordinate space into four quadrants:
- **North-West (NW)**
- **North-East (NE)**
- **South-West (SW)**
- **South-East (SE)**

When the number of geographic coordinates in a leaf node exceeds `NODE_CAPACITY = 8`, the node subdivides into four sub-quadrants and redistributes its points.

### 2.2 Where It Is Used in CivicFix
1. **Duplicate Detection (`GET /api/issues/nearby`)**:
   When a citizen reports a pothole at $(\text{lat}, \text{lng})$, the Quadtree locates all matching category issues within a 100-meter radius using Great-Circle Haversine calculations.
2. **Interactive Map Viewport (`GET /api/issues/map`)**:
   As a user drags or zooms the Leaflet map, a 2D bounding box query $(\text{minLat}, \text{maxLat}, \text{minLng}, \text{maxLng})$ retrieves only the pins visible in the viewport.

### 2.3 Asymptotic Complexity Analysis
- **Insert (`insert`)**: $O(\log n)$ average, $O(n)$ worst-case (extreme coordinate clustering).
- **Range Query (`query_range`)**: $O(k + \log n)$ average, where $k$ is the number of points in the rectangle. Entire quadrants outside the query boundary are pruned in $O(1)$ time.
- **Radius Proximity Query (`query_radius_haversine`)**: $O(k + \log n)$ average.
- **Viva Benchmark Verification**:  
  Across 10,000 spatial coordinates and 1,000 viewport queries:
  - Brute-force linear scan: **29.272 ms**
  - Quadtree index search: **0.802 ms**
  - **Speedup Factor**: **36.5x FASTER** with 100% identical point retrieval verification.

### 2.4 Code Example
```cpp
#include "ds/Quadtree.hpp"

ds::BoundingBox world(28.0, 29.0, 77.0, 78.0);
ds::Quadtree qt(world);

qt.insert(ds::Point(28.6139, 77.2090, 101, 1)); // Insert issue coordinate

// Query 100m proximity
auto nearby = qt.query_radius_haversine(28.6140, 77.2091, 100.0, 1);
```

### 2.5 Rationale
Spatial range queries in standard relational databases require spatial extensions (SpatiaLite) or expensive trigonometric table scans. A custom Quadtree delivers sub-millisecond response times directly in memory.

---

## 3. Trie / Prefix Tree (`Trie.hpp`)

### 3.1 What It Is
A multi-way tree structure where each transition edge corresponds to an ASCII character. Paths from the root to terminal nodes represent indexed words, ticket numbers, or phrases.
Each terminal node contains a list of `SuggestionItem` records (`id`, `ticket`, `text`, `category`).

### 3.2 Where It Is Used in CivicFix
In `GET /api/search/suggest?q=`, as the citizen types in the search box, the Trie provides live autocomplete suggestions (up to 8 items).
Indexed keys include:
- Full issue titles
- Ticket receipts (`CF-0001`, `CF-0027`)
- Category names (`Roads & Potholes`, `Streetlights`)
- Neighborhood areas (`Connaught Place`, `Karol Bagh`)
- Significant title keywords ($\ge 3$ characters)

### 3.3 Asymptotic Complexity Analysis
Let $L$ be the string / prefix length, $\Sigma = 128$ (ASCII alphabet size), and $V$ be the number of nodes visited during suggestion collection:
- **Insert (`insert`)**: $O(L)$ time, $O(L \cdot \Sigma)$ space worst case.
- **Search (`search`)**: $O(L)$ time, $O(1)$ auxiliary space.
- **Prefix Autocomplete (`get_suggestions`)**: $O(L + V)$ time.  
  1. Navigates to the prefix node in $O(L)$.
  2. Uses our hand-written `ds::Queue` to perform a Breadth-First Search (BFS) down the subtree, collecting the first 8 terminal suggestions. BFS guarantees that shortest and closest matches surface first.

### 3.4 Code Example
```cpp
#include "ds/Trie.hpp"

ds::Trie trie;
trie.insert("Pothole on Main St", { 1, "CF-0001", "Pothole on Main St", "Roads" });

// Autocomplete query
auto suggestions = trie.get_suggestions("poth", 8);
```

### 3.5 Rationale
SQL `LIKE '%poth%'` requires full sequential scans over text columns. The Trie evaluates prefixes strictly in $O(L)$ time independent of dataset size $N$.

---

## 4. Stable Merge Sort (`MergeSort.hpp`)

### 4.1 What It Is
A generic, stable divide-and-conquer sorting algorithm implemented without any calls to `std::sort` or `std::stable_sort`.
The array is recursively halved until single-element subarrays are reached, which are then merged in order using an auxiliary buffer.

### 4.2 Where It Is Used in CivicFix
In `GET /api/issues`, issues are sorted by:
- `"newest"`: `created_at DESC`
- `"oldest"`: `created_at ASC`
- `"most_upvoted"`: `upvote_count DESC` (with `created_at DESC` tie-breaker)
- `"priority"`: composite score DESC

### 4.3 Asymptotic Complexity Analysis
- **Time Complexity**: $\Theta(n \log n)$ in best, average, and worst cases.  
  Recurrence: $T(n) = 2T(n/2) + O(n)$.
- **Space Complexity**: $O(n)$ auxiliary memory pre-allocated once to eliminate intermediate memory churn.
- **Stability**: Crucial for UI pagination. Issues with identical upvote counts or identical timestamps maintain their relative insertion order, preventing jumping elements when paginating.

### 4.4 Code Example
```cpp
#include "ds/MergeSort.hpp"

std::vector<db::IssueDetail> items = fetch_filtered_issues();

// Stable sort by upvote count descending
ds::merge_sort(items, [](const db::IssueDetail& a, const db::IssueDetail& b) {
    if (a.issue.upvote_count != b.issue.upvote_count) {
        return a.issue.upvote_count > b.issue.upvote_count;
    }
    return a.issue.created_at > b.issue.created_at;
});
```

### 4.5 Rationale
Ensures deterministic ordering across paginated requests and satisfies the strict ADS requirement for hand-written sorting routines.

---

## 5. Singly-Linked FIFO Queue (`Queue.hpp`)

### 5.1 What It Is
A First-In-First-Out dynamic data structure implemented with `head_` and `tail_` node pointers and an explicit `size_` counter.

### 5.2 Where It Is Used in CivicFix
1. **Trie Autocomplete BFS**:
   Used in `ds::Trie::get_suggestions()` to explore child nodes level-by-level, ensuring that concise prefix matches surface ahead of deep descendant phrases.
2. **Background Tasks & Notifications**:
   Queueing asynchronous email and event dispatches.

### 5.3 Asymptotic Complexity Analysis
- **Enqueue (`enqueue`)**: $O(1)$ time, $O(1)$ space.
- **Dequeue (`dequeue` / `pop`)**: $O(1)$ time, $O(1)$ space.
- **Front (`front`)**: $O(1)$ time.
- **Empty / Size (`empty`, `size`)**: $O(1)$ time.

---

## 6. Closed-Addressing Hash Table (`HashTable.hpp`)

### 6.1 What It Is
A custom hash table with separate chaining (linked list buckets) and dynamic Rehashing when the load factor exceeds $\alpha = 0.75$.
Employs the FNV-1a 64-bit hashing algorithm.

### 6.2 Where It Is Used in CivicFix
1. **Session Authentication (`session_cache_`)**:
   Validates bearer tokens in $O(1)$ time on protected routes (`/api/me`, `POST /api/issues`) without touching the disk.
2. **Email Deduplication (`email_cache_`)**:
   Checks for duplicate user registrations in $O(1)$ time.

### 6.3 Asymptotic Complexity Analysis
- **Insert / Find / Remove**: $O(1)$ average, $O(n)$ worst-case during rare hash collisions.
- **Rehash**: $O(n)$ occurs only when bucket count doubles to maintain $\alpha \le 0.75$.

---

## 7. Dynamic In-Memory Synchronization Architecture

A key requirement in CivicFix is that newly submitted civic reports must instantly appear in both the Quadtree and the Trie without server restart.

```
       Citizen submits report (POST /api/issues)
                        │
                        ▼
             1. SQLite Database Write
       (issues, issue_images table transaction)
                        │
                        ▼
             2. Server::index_issue_ds()
       ┌────────────────┴────────────────┐
       ▼                                 ▼
ds::Quadtree.insert(p)          ds::Trie.insert(title)
• 2D point (lat, lng)           • Full title phrase
• Category ID                   • Ticket ID (CF-0027)
• Issue ID                      • Individual title keywords
       │                                 │
       ▼                                 ▼
GET /api/issues/map             GET /api/search/suggest
Instant viewport pin display    Instant search suggestion
```

Both structures utilize internal `std::mutex` locks, guaranteeing thread-safe reads and writes under concurrent HTTP traffic.

---

## 8. Verification & Viva Benchmark Results

All data structures are verified using the dedicated CMake test target `ds_tests`:

```
=====================================================
  CIVICFIX ADVANCED DATA STRUCTURES TEST SUITE       
=====================================================

=== 1. Max-Heap Tests ===
  [PASS] MaxHeap: size after 1000 pushes
  [PASS] MaxHeap: extract_max maintains descending priority invariant
  [PASS] MaxHeap: empty after extracting all
  [PASS] MaxHeap: extract_top_k(15) matches sorted ground truth

=== 2. Queue (FIFO) Tests ===
  [PASS] Queue: initially empty
  [PASS] Queue: size after 500 enqueues
  [PASS] Queue: FIFO order preserved across all 500 elements
  [PASS] Queue: empty after popping all
  [PASS] Queue: underflow throws std::runtime_error

=== 3. Merge Sort Tests ===
  [PASS] MergeSort: sorts 2000 random integers identically to std::sort
  [PASS] MergeSort: maintains STABILITY on duplicate keys

=== 4. Trie Tests ===
  [PASS] Trie: exact search finds inserted key
  [PASS] Trie: case-insensitivity in search
  [PASS] Trie: search returns false for non-existent word
  [PASS] Trie: starts_with('pot')
  [PASS] Trie: starts_with('wat')
  [PASS] Trie: starts_with('xyz') is false
  [PASS] Trie: get_suggestions('pot') matches brute-force prefix filter (Count = 3)

=== 5. Quadtree Tests ===
  [PASS] Quadtree: size after 1000 insertions
  [PASS] Quadtree: query_range matches linear brute-force scan (Found 52 points)
  [PASS] Quadtree: query_radius_haversine matches linear distance scan (Found 5 points in 5km)

============================================================
  SPEED BENCHMARK: 10,000 RANDOM POINTS (VIVA DEMONSTRATION)
============================================================
Dataset:  10000 spatial coordinates
Workload: 1000 spatial viewport queries (10,000,000 checks in brute force)
------------------------------------------------------------
Plain Loop (O(N) brute force):    29.272 ms
Quadtree (O(K + log N) tree):       0.802 ms
SPEEDUP FACTOR:                   36.512x FASTER
------------------------------------------------------------
Verification: Quadtree and Linear loop matched exactly (11005 points retrieved across 1000 queries).
============================================================

SUMMARY: 21 / 21 tests passed.
```
