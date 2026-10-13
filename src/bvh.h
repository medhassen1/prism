#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include "hittable.h"

namespace prism {

/// Bounding volume hierarchy over bounded objects.
///
/// Built top-down with a binned surface area heuristic and stored as a flat
/// array in depth-first order: the left child of node `i` is always `i + 1`,
/// so only the right child index is kept. Traversal is iterative and visits the
/// nearer child first.
class BVH : public Hittable {
public:
    struct Stats {
        size_t objects = 0;
        size_t nodes = 0;
        size_t leaves = 0;
        size_t max_depth = 0;
        size_t max_leaf_size = 0;
        double sah_cost = 0;  // expected intersection tests per ray under the SAH model
    };

    /// Every object must report a bounding box; throws std::invalid_argument otherwise.
    explicit BVH(std::vector<std::shared_ptr<Hittable>> objects);

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override;
    bool bounding_box(AABB& box) const override;

    const Stats& stats() const { return stats_; }

    static constexpr int kLeafSize = 4;
    static constexpr int kBins = 12;

private:
    struct Node {
        AABB box;
        uint32_t offset = 0;  // leaf: first primitive; interior: right child index
        uint16_t count = 0;   // leaf: primitive count; interior: 0
        uint8_t axis = 0;     // interior: split axis
    };
    struct BuildItem {
        AABB box;
        Point3 centroid;
        uint32_t index;
    };

    uint32_t build(std::vector<BuildItem>& items, size_t begin, size_t end, size_t depth);
    void finalize_stats();

    std::vector<std::shared_ptr<Hittable>> prims_;
    std::vector<Node> nodes_;
    Stats stats_;
};

}  // namespace prism
