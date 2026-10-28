#pragma once

#include <vector>
#include <cmath>
#include <memory>
#include <mutex>
#include <algorithm>
#include <cstddef>

/**
 * ============================================================================
 * HAND-WRITTEN 2D QUADTREE FOR SPATIAL INDEXING (src/ds/Quadtree.hpp)
 * ============================================================================
 * 
 * ALGORITHM & DESIGN OVERVIEW:
 * A custom two-dimensional spatial partitioning tree. The 2D geographical space
 * (latitude, longitude) is recursively divided into four quadrants:
 * - North-West (NW)
 * - North-East (NE)
 * - South-West (SW)
 * - South-East (SE)
 * 
 * In CivicFix, the Quadtree powers:
 * 1. GET /api/issues/nearby?lat=...&lng=...&category=...
 *    Instant proximity search (e.g. 100 meters duplicate detection) without a full
 *    table scan or expensive database-level bounding box calculations.
 * 2. GET /api/issues/map?minLat=...&maxLat=...&minLng=...&maxLng=...
 *    Visible viewport range queries for the Leaflet interactive map, fetching only
 *    issues within the current viewport bounding box.
 * 
 * ----------------------------------------------------------------------------
 * BIG-O ASYMPTOTIC COMPLEXITY ANALYSIS:
 * 
 * Let N = total issues/points in the system,
 * Let K = number of points reported in the query region,
 * Let D = maximum depth of the tree (typically O(log N)).
 * 
 * 1. INSERT (insert):
 *    - Time Complexity:
 *        * Average Case: O(log N)
 *        * Worst Case:   O(N) (degenerate spatial clustering at identical coordinates)
 *      Traverses down the tree to find the enclosing quadrant leaf. When leaf capacity
 *      (NODE_CAPACITY = 8) is exceeded, the node subdivides into 4 children and
 *      redistributes its points.
 *    - Space Complexity: O(1) auxiliary per insertion. Total tree size is O(N).
 * 
 * 2. RANGE QUERY (query_range):
 *    - Time Complexity:
 *        * Average Case: O(K + log N)
 *        * Worst Case:   O(N) (if search box spans the entire global boundary)
 *      Prunes quadrants whose bounding boxes do not intersect the query box,
 *      achieving logarithmic spatial elimination.
 *    - Space Complexity: O(K) for output results.
 * 
 * 3. RADIUS / PROXIMITY QUERY (query_radius_haversine):
 *    - Time Complexity: O(K + log N)
 *      Computes a conservative coordinate bounding box around (center_lat, center_lng)
 *      with margin = radius / 111,000 meters. Prunes out-of-range quadrants, then
 *      computes exact Great-Circle Haversine distances on candidates.
 * 
 * 4. CLEAR:
 *    - Time Complexity: O(N)
 *      Frees all allocated tree nodes.
 * ============================================================================
 */

namespace ds {

struct Point {
    double lat{0.0};
    double lng{0.0};
    int id{0};
    int category_id{0};

    Point() = default;
    Point(double latitude, double longitude, int issue_id, int cat_id = 0)
        : lat(latitude), lng(longitude), id(issue_id), category_id(cat_id) {}
};

struct BoundingBox {
    double min_lat{-90.0};
    double max_lat{90.0};
    double min_lng{-180.0};
    double max_lng{180.0};

    BoundingBox() = default;
    BoundingBox(double min_lt, double max_lt, double min_lg, double max_lg)
        : min_lat(min_lt), max_lat(max_lt), min_lng(min_lg), max_lng(max_lg) {}

    /**
     * @brief Checks whether a point lies within this bounding box.
     * @complexity Time: O(1)
     */
    [[nodiscard]] bool contains(const Point& p) const noexcept {
        return (p.lat >= min_lat && p.lat <= max_lat &&
                p.lng >= min_lng && p.lng <= max_lng);
    }

    /**
     * @brief Checks whether another bounding box intersects with this one.
     * @complexity Time: O(1)
     */
    [[nodiscard]] bool intersects(const BoundingBox& other) const noexcept {
        return !(other.min_lng > max_lng ||
                 other.max_lng < min_lng ||
                 other.min_lat > max_lat ||
                 other.max_lat < min_lat);
    }

    [[nodiscard]] double center_lat() const noexcept {
        return min_lat + (max_lat - min_lat) / 2.0;
    }

    [[nodiscard]] double center_lng() const noexcept {
        return min_lng + (max_lng - min_lng) / 2.0;
    }
};

/**
 * @brief Computes Great-Circle distance between two points in meters using the Haversine formula.
 * @complexity Time: O(1)
 */
inline double haversine_distance_meters(double lat1, double lng1, double lat2, double lng2) noexcept {
    constexpr double EARTH_RADIUS_METERS = 6371000.0;
    constexpr double PI = 3.14159265358979323846;

    double dLat = (lat2 - lat1) * (PI / 180.0);
    double dLng = (lng2 - lng1) * (PI / 180.0);

    double radLat1 = lat1 * (PI / 180.0);
    double radLat2 = lat2 * (PI / 180.0);

    double a = std::sin(dLat / 2.0) * std::sin(dLat / 2.0) +
               std::cos(radLat1) * std::cos(radLat2) *
               std::sin(dLng / 2.0) * std::sin(dLng / 2.0);

    double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));
    return EARTH_RADIUS_METERS * c;
}

class Quadtree {
public:
    static constexpr std::size_t NODE_CAPACITY = 8;
    static constexpr std::size_t MAX_DEPTH = 18;

private:
    struct Node {
        BoundingBox boundary;
        std::vector<Point> points;
        std::size_t depth{0};
        bool is_divided{false};

        // Four child quadrants
        Node* nw{nullptr};
        Node* ne{nullptr};
        Node* sw{nullptr};
        Node* se{nullptr};

        Node(const BoundingBox& box, std::size_t d = 0)
            : boundary(box), depth(d) {
            points.reserve(NODE_CAPACITY);
        }

        ~Node() {
            delete nw;
            delete ne;
            delete sw;
            delete se;
        }

        /**
         * @brief Subdivides the current node into 4 quadrant children.
         * @complexity Time: O(1)
         */
        void subdivide() {
            double mid_lat = boundary.center_lat();
            double mid_lng = boundary.center_lng();

            // NW: lat [mid..max], lng [min..mid]
            nw = new Node(BoundingBox(mid_lat, boundary.max_lat, boundary.min_lng, mid_lng), depth + 1);
            // NE: lat [mid..max], lng [mid..max]
            ne = new Node(BoundingBox(mid_lat, boundary.max_lat, mid_lng, boundary.max_lng), depth + 1);
            // SW: lat [min..mid], lng [min..mid]
            sw = new Node(BoundingBox(boundary.min_lat, mid_lat, boundary.min_lng, mid_lng), depth + 1);
            // SE: lat [min..mid], lng [mid..max]
            se = new Node(BoundingBox(boundary.min_lat, mid_lat, mid_lng, boundary.max_lng), depth + 1);

            is_divided = true;

            // Re-distribute existing points into matching child quadrants
            std::vector<Point> old_points = std::move(points);
            points.clear();

            for (const auto& p : old_points) {
                insert_into_children(p);
            }
        }

        bool insert_into_children(const Point& p) {
            if (nw->boundary.contains(p)) return nw->insert(p);
            if (ne->boundary.contains(p)) return ne->insert(p);
            if (sw->boundary.contains(p)) return sw->insert(p);
            if (se->boundary.contains(p)) return se->insert(p);
            // Edge case on boundaries: push to first child that accepts it
            return nw->insert(p);
        }

        /**
         * @brief Recursive point insertion.
         * @complexity Time: O(log N) average, O(N) worst
         */
        bool insert(const Point& p) {
            if (!boundary.contains(p)) {
                return false;
            }

            if (!is_divided) {
                if (points.size() < NODE_CAPACITY || depth >= MAX_DEPTH) {
                    points.push_back(p);
                    return true;
                }
                subdivide();
            }

            return insert_into_children(p);
        }

        /**
         * @brief Recursive range query within a bounding box.
         * @complexity Time: O(K + log N)
         */
        void query_range(const BoundingBox& range, std::vector<Point>& results) const {
            if (!boundary.intersects(range)) {
                return; // Spatial pruning: eliminate entire quadrant
            }

            for (const auto& p : points) {
                if (range.contains(p)) {
                    results.push_back(p);
                }
            }

            if (is_divided) {
                nw->query_range(range, results);
                ne->query_range(range, results);
                sw->query_range(range, results);
                se->query_range(range, results);
            }
        }

        /**
         * @brief Removes a point by issue ID.
         */
        bool remove(int issue_id) {
            for (auto it = points.begin(); it != points.end(); ++it) {
                if (it->id == issue_id) {
                    points.erase(it);
                    return true;
                }
            }

            if (is_divided) {
                if (nw->remove(issue_id)) return true;
                if (ne->remove(issue_id)) return true;
                if (sw->remove(issue_id)) return true;
                if (se->remove(issue_id)) return true;
            }

            return false;
        }
    };

    Node* root_{nullptr};
    BoundingBox root_bounds_;
    std::size_t size_{0};
    mutable std::mutex mutex_;

public:
    /**
     * @brief Constructs Quadtree spanning world or regional coordinates.
     */
    explicit Quadtree(const BoundingBox& bounds = BoundingBox(-90.0, 90.0, -180.0, 180.0))
        : root_(new Node(bounds)), root_bounds_(bounds), size_(0) {}

    ~Quadtree() {
        delete root_;
    }

    // Non-copyable
    Quadtree(const Quadtree&) = delete;
    Quadtree& operator=(const Quadtree&) = delete;

    /**
     * @brief Inserts a point into the Quadtree.
     * @complexity Time: O(log N) average, Space: O(1) auxiliary
     */
    bool insert(const Point& point) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (root_->insert(point)) {
            ++size_;
            return true;
        }
        return false;
    }

    /**
     * @brief Queries all points located within the given rectangular coordinate range.
     * @complexity Time: O(K + log N) average, Space: O(K) for results
     */
    std::vector<Point> query_range(const BoundingBox& range) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Point> results;
        root_->query_range(range, results);
        return results;
    }

    /**
     * @brief Proximity search querying all points within radius_meters of (center_lat, center_lng).
     * @param center_lat Center latitude
     * @param center_lng Center longitude
     * @param radius_meters Radius in meters
     * @param category_filter Optional category ID filter (0 = all categories)
     * 
     * @complexity Time: O(K + log N), Space: O(K)
     */
    std::vector<Point> query_radius_haversine(double center_lat, double center_lng, 
                                             double radius_meters, int category_filter = 0) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Point> results;

        // Approximate 1 degree latitude ~= 111,320 meters
        double delta_lat = radius_meters / 111320.0;
        // 1 degree longitude ~= 111,320 * cos(lat) meters
        constexpr double PI = 3.14159265358979323846;
        double radLat = center_lat * (PI / 180.0);
        double cosLat = std::abs(std::cos(radLat));
        double delta_lng = radius_meters / (111320.0 * (cosLat > 0.01 ? cosLat : 0.01));

        BoundingBox search_box(
            center_lat - delta_lat,
            center_lat + delta_lat,
            center_lng - delta_lng,
            center_lng + delta_lng
        );

        // Step 1: Sub-linear logarithmic quadtree query to find candidate points
        std::vector<Point> candidates;
        root_->query_range(search_box, candidates);

        // Step 2: Accurate Great-Circle distance validation
        for (const auto& pt : candidates) {
            if (category_filter > 0 && pt.category_id != category_filter) {
                continue;
            }
            double dist = haversine_distance_meters(center_lat, center_lng, pt.lat, pt.lng);
            if (dist <= radius_meters) {
                results.push_back(pt);
            }
        }

        return results;
    }

    /**
     * @brief Removes a point by issue ID.
     * @complexity Time: O(N) worst case traversal
     */
    bool remove(int issue_id) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (root_->remove(issue_id)) {
            if (size_ > 0) --size_;
            return true;
        }
        return false;
    }

    /**
     * @brief Clears the entire quadtree.
     * @complexity Time: O(N)
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        delete root_;
        root_ = new Node(root_bounds_);
        size_ = 0;
    }

    /**
     * @brief Returns total points indexed.
     * @complexity Time: O(1)
     */
    [[nodiscard]] std::size_t size() const noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        return size_;
    }
};

} // namespace ds
