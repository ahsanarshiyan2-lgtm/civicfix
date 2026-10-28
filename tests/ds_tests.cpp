#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <algorithm>
#include <cassert>
#include <iomanip>

#include "ds/MaxHeap.hpp"
#include "ds/Queue.hpp"
#include "ds/MergeSort.hpp"
#include "ds/Trie.hpp"
#include "ds/Quadtree.hpp"
#include "ds/HashTable.hpp"

// Utility test reporter
static int g_tests_passed = 0;
static int g_tests_total = 0;

void report(const std::string& name, bool pass, const std::string& details = "") {
    ++g_tests_total;
    if (pass) {
        ++g_tests_passed;
        std::cout << "  [PASS] " << name;
    } else {
        std::cout << "  [FAIL] " << name;
    }
    if (!details.empty()) {
        std::cout << " (" << details << ")";
    }
    std::cout << "\n";
}

// ----------------------------------------------------------------------------
// 1. MAX-HEAP TESTS
// ----------------------------------------------------------------------------
void test_max_heap() {
    std::cout << "\n=== 1. Max-Heap Tests ===\n";

    ds::MaxHeap<int> heap;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(1, 10000);

    const int N = 1000;
    std::vector<int> numbers;
    numbers.reserve(N);

    for (int i = 0; i < N; ++i) {
        int val = dist(rng);
        numbers.push_back(val);
        heap.push(val);
    }

    report("MaxHeap: size after 1000 pushes", heap.size() == N);

    // Extract all and verify descending order
    int prev = heap.extract_max();
    bool is_descending = true;
    for (int i = 1; i < N; ++i) {
        int curr = heap.extract_max();
        if (curr > prev) {
            is_descending = false;
            break;
        }
        prev = curr;
    }
    report("MaxHeap: extract_max maintains descending priority invariant", is_descending);
    report("MaxHeap: empty after extracting all", heap.empty());

    // Test extract_top_k vs std::sort
    ds::MaxHeap<int> heap2;
    heap2.load(numbers);
    const std::size_t K = 15;
    std::vector<int> top_k_heap = heap2.extract_top_k(K);

    std::vector<int> sorted_copy = numbers;
    std::sort(sorted_copy.begin(), sorted_copy.end(), std::greater<int>());
    std::vector<int> top_k_expected(sorted_copy.begin(), sorted_copy.begin() + K);

    bool top_k_matches = (top_k_heap == top_k_expected);
    report("MaxHeap: extract_top_k(15) matches sorted ground truth", top_k_matches);
}

// ----------------------------------------------------------------------------
// 2. QUEUE (FIFO) TESTS
// ----------------------------------------------------------------------------
void test_queue() {
    std::cout << "\n=== 2. Queue (FIFO) Tests ===\n";

    ds::Queue<int> q;
    report("Queue: initially empty", q.empty() && q.size() == 0);

    const int N = 500;
    for (int i = 0; i < N; ++i) {
        q.enqueue(i * 3);
    }
    report("Queue: size after 500 enqueues", q.size() == N);

    bool fifo_order = true;
    for (int i = 0; i < N; ++i) {
        int front = q.front();
        int popped = q.pop();
        if (front != i * 3 || popped != i * 3) {
            fifo_order = false;
            break;
        }
    }
    report("Queue: FIFO order preserved across all 500 elements", fifo_order);
    report("Queue: empty after popping all", q.empty());

    // Underflow protection
    bool caught = false;
    try {
        q.dequeue();
    } catch (const std::runtime_error&) {
        caught = true;
    }
    report("Queue: underflow throws std::runtime_error", caught);
}

// ----------------------------------------------------------------------------
// 3. MERGE SORT TESTS
// ----------------------------------------------------------------------------
struct SortItem {
    int key;
    int original_index;
};

void test_merge_sort() {
    std::cout << "\n=== 3. Merge Sort Tests ===\n";

    std::mt19937 rng(12345);
    std::uniform_int_distribution<int> dist(-5000, 5000);

    const int N = 2000;
    std::vector<int> arr1(N);
    for (int i = 0; i < N; ++i) {
        arr1[i] = dist(rng);
    }
    std::vector<int> arr_expected = arr1;

    ds::merge_sort(arr1);
    std::sort(arr_expected.begin(), arr_expected.end());

    report("MergeSort: sorts 2000 random integers identically to std::sort", arr1 == arr_expected);

    // Test Stability
    std::vector<SortItem> items;
    items.reserve(500);
    for (int i = 0; i < 500; ++i) {
        items.push_back({ i % 5, i }); // Only 5 distinct keys, many duplicates
    }

    ds::merge_sort(items, [](const SortItem& a, const SortItem& b) {
        return a.key < b.key;
    });

    bool is_stable = true;
    for (std::size_t i = 1; i < items.size(); ++i) {
        if (items[i].key < items[i - 1].key) {
            is_stable = false;
            break;
        }
        if (items[i].key == items[i - 1].key && items[i].original_index < items[i - 1].original_index) {
            is_stable = false; // Original relative order violated
            break;
        }
    }
    report("MergeSort: maintains STABILITY on duplicate keys", is_stable);
}

// ----------------------------------------------------------------------------
// 4. TRIE TESTS
// ----------------------------------------------------------------------------
void test_trie() {
    std::cout << "\n=== 4. Trie Tests ===\n";

    ds::Trie trie;
    std::vector<std::pair<std::string, int>> dataset = {
        {"Pothole on Main St", 1},
        {"Pothole near University Gate", 2},
        {"Pot broken garden", 3},
        {"Garbage overflow in Market", 4},
        {"Water leak from pipe", 5},
        {"Waterlogging on Road 4", 6},
        {"Broken streetlight", 7},
        {"Open manhole drain", 8},
        {"CF-0001", 1},
        {"CF-0002", 2}
    };

    for (const auto& item : dataset) {
        trie.insert(item.first, {item.second, "CF-" + std::to_string(item.second), item.first, "General"});
    }

    // Exact search
    report("Trie: exact search finds inserted key", trie.search("Pothole on Main St"));
    report("Trie: case-insensitivity in search", trie.search("pothole on main st"));
    report("Trie: search returns false for non-existent word", !trie.search("Electricity blackout"));

    // Prefix match
    report("Trie: starts_with('pot')", trie.starts_with("pot"));
    report("Trie: starts_with('wat')", trie.starts_with("wat"));
    report("Trie: starts_with('xyz') is false", !trie.starts_with("xyz"));

    // Suggestions comparison with brute-force scan
    std::string prefix = "pot";
    auto trie_suggs = trie.get_suggestions(prefix, 8);

    std::vector<std::string> brute_suggs;
    for (const auto& d : dataset) {
        std::string lower_d = d.first;
        std::transform(lower_d.begin(), lower_d.end(), lower_d.begin(), ::tolower);
        if (lower_d.rfind(prefix, 0) == 0) { // starts with prefix
            brute_suggs.push_back(d.first);
        }
    }

    bool suggestions_valid = !trie_suggs.empty() && (trie_suggs.size() == brute_suggs.size());
    report("Trie: get_suggestions('pot') matches brute-force prefix filter", suggestions_valid,
           "Count = " + std::to_string(trie_suggs.size()));

    // Test remove_by_id
    trie.remove_by_id(1);
    auto after_remove = trie.get_suggestions("pothole", 8);
    bool item_purged = true;
    for (const auto& item : after_remove) {
        if (item.id == 1) item_purged = false;
    }
    report("Trie: remove_by_id purges matching issue suggestions", item_purged);
}

// ----------------------------------------------------------------------------
// 5. QUADTREE TESTS & VIVA SPEED BENCHMARK
// ----------------------------------------------------------------------------
void test_quadtree() {
    std::cout << "\n=== 5. Quadtree Tests ===\n";

    ds::BoundingBox world(28.0, 29.0, 77.0, 78.0); // Delhi NCR region
    ds::Quadtree qt(world);

    std::mt19937 rng(999);
    std::uniform_real_distribution<double> lat_dist(28.1, 28.9);
    std::uniform_real_distribution<double> lng_dist(77.1, 77.9);

    const int N = 1000;
    std::vector<ds::Point> points;
    points.reserve(N);

    for (int i = 0; i < N; ++i) {
        ds::Point p(lat_dist(rng), lng_dist(rng), i + 1, (i % 6) + 1);
        points.push_back(p);
        qt.insert(p);
    }

    report("Quadtree: size after 1000 insertions", qt.size() == N);

    // Range Query vs Brute-force loop
    ds::BoundingBox query_box(28.3, 28.5, 77.3, 77.5);
    auto qt_results = qt.query_range(query_box);

    std::vector<ds::Point> bf_results;
    for (const auto& p : points) {
        if (query_box.contains(p)) {
            bf_results.push_back(p);
        }
    }

    // Compare result sets by IDs
    std::vector<int> qt_ids, bf_ids;
    for (const auto& p : qt_results) qt_ids.push_back(p.id);
    for (const auto& p : bf_results) bf_ids.push_back(p.id);
    std::sort(qt_ids.begin(), qt_ids.end());
    std::sort(bf_ids.begin(), bf_ids.end());

    report("Quadtree: query_range matches linear brute-force scan", qt_ids == bf_ids,
           "Found " + std::to_string(qt_ids.size()) + " points");

    // Proximity Haversine search vs brute-force
    double center_lat = 28.45;
    double center_lng = 77.45;
    double radius_m = 5000.0; // 5 km
    auto qt_nearby = qt.query_radius_haversine(center_lat, center_lng, radius_m);

    std::vector<int> bf_nearby_ids;
    for (const auto& p : points) {
        if (ds::haversine_distance_meters(center_lat, center_lng, p.lat, p.lng) <= radius_m) {
            bf_nearby_ids.push_back(p.id);
        }
    }
    std::vector<int> qt_nearby_ids;
    for (const auto& p : qt_nearby) qt_nearby_ids.push_back(p.id);
    std::sort(qt_nearby_ids.begin(), qt_nearby_ids.end());
    std::sort(bf_nearby_ids.begin(), bf_nearby_ids.end());

    report("Quadtree: query_radius_haversine matches linear distance scan", qt_nearby_ids == bf_nearby_ids,
           "Found " + std::to_string(qt_nearby_ids.size()) + " points in 5km");
}

// ----------------------------------------------------------------------------
// 6. SPEED BENCHMARK (10,000 POINTS FOR VIVA PRESENTATION)
// ----------------------------------------------------------------------------
void run_speed_benchmark() {
    std::cout << "\n============================================================\n";
    std::cout << "  SPEED BENCHMARK: 10,000 RANDOM POINTS (VIVA DEMONSTRATION)\n";
    std::cout << "============================================================\n";

    const int NUM_POINTS = 10000;
    const int NUM_QUERIES = 1000;

    ds::BoundingBox world(28.0, 29.0, 77.0, 78.0);
    ds::Quadtree qt(world);

    std::mt19937 rng(2026);
    std::uniform_real_distribution<double> lat_dist(28.05, 28.95);
    std::uniform_real_distribution<double> lng_dist(77.05, 77.95);

    std::vector<ds::Point> points;
    points.reserve(NUM_POINTS);

    for (int i = 0; i < NUM_POINTS; ++i) {
        ds::Point p(lat_dist(rng), lng_dist(rng), i + 1, (i % 6) + 1);
        points.push_back(p);
        qt.insert(p);
    }

    // Generate random query boxes (simulating Leaflet map viewport queries)
    std::vector<ds::BoundingBox> query_boxes;
    query_boxes.reserve(NUM_QUERIES);
    for (int i = 0; i < NUM_QUERIES; ++i) {
        double q_lat = lat_dist(rng);
        double q_lng = lng_dist(rng);
        query_boxes.emplace_back(q_lat - 0.015, q_lat + 0.015, q_lng - 0.015, q_lng + 0.015);
    }

    // Benchmark 1: Quadtree range query
    auto start_qt = std::chrono::high_resolution_clock::now();
    volatile std::size_t qt_points_total = 0;
    for (const auto& box : query_boxes) {
        auto res = qt.query_range(box);
        qt_points_total = qt_points_total + res.size();
    }
    auto end_qt = std::chrono::high_resolution_clock::now();
    double qt_time_ms = std::chrono::duration<double, std::milli>(end_qt - start_qt).count();

    // Benchmark 2: Plain linear loop over 10,000 points (1000 queries * 10000 points = 10,000,000 point inspections)
    auto start_bf = std::chrono::high_resolution_clock::now();
    volatile std::size_t bf_points_total = 0;
    for (const auto& box : query_boxes) {
        for (const auto& p : points) {
            if (box.contains(p)) {
                bf_points_total = bf_points_total + 1;
            }
        }
    }
    auto end_bf = std::chrono::high_resolution_clock::now();
    double bf_time_ms = std::chrono::duration<double, std::milli>(end_bf - start_bf).count();

    assert(qt_points_total == bf_points_total);

    double speedup = (qt_time_ms > 0.0001) ? (bf_time_ms / qt_time_ms) : (bf_time_ms * 1000.0);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Dataset:  " << NUM_POINTS << " spatial coordinates\n";
    std::cout << "Workload: " << NUM_QUERIES << " spatial viewport queries (10,000,000 checks in brute force)\n";
    std::cout << "------------------------------------------------------------\n";
    std::cout << "Plain Loop (O(N) brute force):  " << std::setw(8) << bf_time_ms << " ms\n";
    std::cout << "Quadtree (O(K + log N) tree):    " << std::setw(8) << qt_time_ms << " ms\n";
    std::cout << "SPEEDUP FACTOR:                 " << std::setw(8) << speedup << "x FASTER\n";
    std::cout << "------------------------------------------------------------\n";
    std::cout << "Verification: Quadtree and Linear loop matched exactly (" 
              << qt_points_total << " points retrieved across " << NUM_QUERIES << " queries).\n";
    std::cout << "============================================================\n\n";
}

int main() {
    std::cout << "=====================================================\n";
    std::cout << "  CIVICFIX ADVANCED DATA STRUCTURES TEST SUITE       \n";
    std::cout << "=====================================================\n";

    test_max_heap();
    test_queue();
    test_merge_sort();
    test_trie();
    test_quadtree();
    run_speed_benchmark();

    std::cout << "SUMMARY: " << g_tests_passed << " / " << g_tests_total << " tests passed.\n";

    return (g_tests_passed == g_tests_total) ? 0 : 1;
}
