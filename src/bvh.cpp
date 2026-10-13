#include "bvh.h"

#include <algorithm>
#include <stdexcept>

namespace prism {

namespace {
constexpr size_t kMaxDepth = 64;
}

BVH::BVH(std::vector<std::shared_ptr<Hittable>> objects) {
    if (objects.empty()) return;
    std::vector<BuildItem> items;
    items.reserve(objects.size());
    for (size_t i = 0; i < objects.size(); ++i) {
        AABB b;
        if (!objects[i]->bounding_box(b)) {
            throw std::invalid_argument("BVH requires bounded objects");
        }
        items.push_back({b, b.centroid(), static_cast<uint32_t>(i)});
    }
    nodes_.reserve(objects.size() * 2);
    build(items, 0, items.size(), 0);

    // Reorder the primitives to match the order the build settled on.
    prims_.reserve(objects.size());
    for (const auto& it : items) prims_.push_back(std::move(objects[it.index]));
    stats_.objects = prims_.size();
    finalize_stats();
}

uint32_t BVH::build(std::vector<BuildItem>& items, size_t begin, size_t end, size_t depth) {
    const uint32_t node_index = static_cast<uint32_t>(nodes_.size());
    nodes_.emplace_back();

    AABB bounds, centroids;
    for (size_t i = begin; i < end; ++i) {
        bounds.expand(items[i].box);
        centroids.expand(items[i].centroid);
    }
    const size_t n = end - begin;
    nodes_[node_index].box = bounds;

    auto make_leaf = [&]() {
        nodes_[node_index].offset = static_cast<uint32_t>(begin);
        nodes_[node_index].count = static_cast<uint16_t>(n);
        return node_index;
    };

    const int axis = centroids.longest_axis();
    const double extent = centroids.extent()[axis];
    // A leaf stores its size in 16 bits; only absurdly clustered input can exceed that.
    const bool fits_leaf = n <= 0xFFFF;
    if (n <= 1 || ((extent <= 0 || depth >= kMaxDepth) && fits_leaf)) return make_leaf();

    size_t mid = begin;
    bool split_found = false;

    if (extent > 0) {
        // Binned SAH along the longest centroid axis.
        struct Bin {
            AABB box;
            size_t count = 0;
        } bins[kBins];
        auto bin_of = [&](const BuildItem& it) {
            int b = static_cast<int>(kBins * ((it.centroid[axis] - centroids.lo[axis]) / extent));
            return std::min(b, kBins - 1);
        };
        for (size_t i = begin; i < end; ++i) {
            Bin& b = bins[bin_of(items[i])];
            b.box.expand(items[i].box);
            ++b.count;
        }
        // Sweep from both ends to get the cost of splitting after each bin.
        double left_area[kBins - 1], right_area[kBins - 1];
        size_t left_count[kBins - 1], right_count[kBins - 1];
        AABB acc;
        size_t cnt = 0;
        for (int i = 0; i < kBins - 1; ++i) {
            acc.expand(bins[i].box);
            cnt += bins[i].count;
            left_area[i] = acc.surface_area();
            left_count[i] = cnt;
        }
        acc = AABB();
        cnt = 0;
        for (int i = kBins - 1; i > 0; --i) {
            acc.expand(bins[i].box);
            cnt += bins[i].count;
            right_area[i - 1] = acc.surface_area();
            right_count[i - 1] = cnt;
        }
        double best_cost = kInfinity;
        int best = -1;
        for (int i = 0; i < kBins - 1; ++i) {
            if (left_count[i] == 0 || right_count[i] == 0) continue;
            double cost = left_area[i] * left_count[i] + right_area[i] * right_count[i];
            if (cost < best_cost) {
                best_cost = cost;
                best = i;
            }
        }
        if (best >= 0) {
            const double total_area = bounds.surface_area();
            const double split_cost = 0.5 + (total_area > 0 ? best_cost / total_area : 0);
            // Keep small nodes as leaves when splitting is not clearly cheaper.
            if (n <= static_cast<size_t>(kLeafSize) && split_cost >= static_cast<double>(n)) {
                return make_leaf();
            }
            auto it = std::partition(items.begin() + begin, items.begin() + end,
                                     [&](const BuildItem& item) { return bin_of(item) <= best; });
            mid = static_cast<size_t>(it - items.begin());
            split_found = mid > begin && mid < end;
        }
    }

    if (!split_found) {
        // Degenerate SAH (e.g. many identical centroids): fall back to a median split.
        mid = begin + n / 2;
        std::nth_element(items.begin() + begin, items.begin() + mid, items.begin() + end,
                         [&](const BuildItem& a, const BuildItem& b) {
                             return a.centroid[axis] < b.centroid[axis];
                         });
    }

    build(items, begin, mid, depth + 1);
    const uint32_t right = build(items, mid, end, depth + 1);
    nodes_[node_index].offset = right;
    nodes_[node_index].count = 0;
    nodes_[node_index].axis = static_cast<uint8_t>(axis);
    return node_index;
}

void BVH::finalize_stats() {
    stats_.nodes = nodes_.size();
    if (nodes_.empty()) return;
    const double root_area = nodes_[0].box.surface_area();

    // Walk with an explicit stack to record depth and the SAH cost estimate.
    struct Frame {
        uint32_t index;
        size_t depth;
    };
    std::vector<Frame> stack{{0, 1}};
    double cost = 0;
    while (!stack.empty()) {
        Frame f = stack.back();
        stack.pop_back();
        const Node& node = nodes_[f.index];
        stats_.max_depth = std::max(stats_.max_depth, f.depth);
        double rel = root_area > 0 ? node.box.surface_area() / root_area : 1.0;
        if (node.count > 0) {
            ++stats_.leaves;
            stats_.max_leaf_size = std::max<size_t>(stats_.max_leaf_size, node.count);
            cost += rel * node.count;
        } else {
            cost += rel * 0.5;  // visiting an interior node
            stack.push_back({f.index + 1, f.depth + 1});
            stack.push_back({node.offset, f.depth + 1});
        }
    }
    stats_.sah_cost = cost;
}

bool BVH::bounding_box(AABB& box) const {
    if (nodes_.empty()) return false;
    box = nodes_[0].box;
    return true;
}

bool BVH::hit(const Ray& r, Interval t_range, HitRecord& rec) const {
    if (nodes_.empty()) return false;
    const Vec3 inv{1.0 / r.direction.x, 1.0 / r.direction.y, 1.0 / r.direction.z};
    const bool negative[3] = {inv.x < 0, inv.y < 0, inv.z < 0};

    uint32_t stack[2 * kMaxDepth + 2];
    int sp = 0;
    uint32_t current = 0;
    double closest = t_range.max;
    bool any = false;
    HitRecord tmp;

    for (;;) {
        const Node& node = nodes_[current];
        if (node.box.hit(r.origin, inv, Interval(t_range.min, closest))) {
            if (node.count > 0) {
                for (uint16_t i = 0; i < node.count; ++i) {
                    if (prims_[node.offset + i]->hit(r, Interval(t_range.min, closest), tmp)) {
                        any = true;
                        closest = tmp.t;
                        rec = tmp;
                    }
                }
                if (sp == 0) break;
                current = stack[--sp];
            } else if (negative[node.axis]) {
                // The ray travels toward -axis, so the right child is nearer.
                stack[sp++] = current + 1;
                current = node.offset;
            } else {
                stack[sp++] = node.offset;
                current = current + 1;
            }
        } else {
            if (sp == 0) break;
            current = stack[--sp];
        }
    }
    return any;
}

}  // namespace prism
