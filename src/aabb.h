#pragma once
#include <algorithm>
#include <cmath>

#include "interval.h"
#include "ray.h"
#include "vec3.h"

namespace prism {

/// Axis-aligned bounding box. A default-constructed box is empty and absorbs
/// the first point or box merged into it.
struct AABB {
    Point3 lo{kInfinity, kInfinity, kInfinity};
    Point3 hi{-kInfinity, -kInfinity, -kInfinity};

    constexpr AABB() = default;
    constexpr AABB(const Point3& a, const Point3& b) : lo(a), hi(b) {}

    bool empty() const { return lo.x > hi.x || lo.y > hi.y || lo.z > hi.z; }

    void expand(const Point3& p) {
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
    void expand(const AABB& o) {
        if (o.empty()) return;
        expand(o.lo);
        expand(o.hi);
    }

    Vec3 extent() const { return empty() ? Vec3{0, 0, 0} : hi - lo; }
    Point3 centroid() const { return 0.5 * (lo + hi); }

    /// Index of the longest side: 0 = x, 1 = y, 2 = z.
    int longest_axis() const {
        Vec3 e = extent();
        if (e.x >= e.y && e.x >= e.z) return 0;
        return e.y >= e.z ? 1 : 2;
    }

    double surface_area() const {
        if (empty()) return 0;
        Vec3 e = extent();
        return 2 * (e.x * e.y + e.y * e.z + e.z * e.x);
    }

    /// Grow every side by `pad` (used so flat shapes still have volume).
    AABB padded(double pad) const {
        return AABB(lo - Vec3(pad, pad, pad), hi + Vec3(pad, pad, pad));
    }

    bool contains(const Point3& p) const {
        return p.x >= lo.x && p.x <= hi.x && p.y >= lo.y && p.y <= hi.y && p.z >= lo.z && p.z <= hi.z;
    }

    /// Slab test with a precomputed reciprocal direction.
    bool hit(const Point3& origin, const Vec3& inv_dir, Interval t) const {
        for (int a = 0; a < 3; ++a) {
            double t0 = (lo[a] - origin[a]) * inv_dir[a];
            double t1 = (hi[a] - origin[a]) * inv_dir[a];
            if (t0 > t1) std::swap(t0, t1);
            t.min = t0 > t.min ? t0 : t.min;
            t.max = t1 < t.max ? t1 : t.max;
            if (t.max < t.min) return false;
        }
        return true;
    }

    bool hit(const Ray& r, Interval t) const {
        Vec3 inv{1.0 / r.direction.x, 1.0 / r.direction.y, 1.0 / r.direction.z};
        return hit(r.origin, inv, t);
    }
};

inline AABB merge(const AABB& a, const AABB& b) {
    AABB out = a;
    out.expand(b);
    return out;
}

}  // namespace prism
