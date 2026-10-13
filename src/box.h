#pragma once
#include <algorithm>
#include <cmath>
#include <memory>

#include "hittable.h"
#include "material.h"

namespace prism {

/// Axis-aligned box using the slab method. Rotate it with an Instance.
class Box : public Hittable {
public:
    Box(const Point3& a, const Point3& b, std::shared_ptr<Material> mat)
        : min_({std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}),
          max_({std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}),
          material_(std::move(mat)) {}

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        double t0 = t_range.min, t1 = t_range.max;
        int axis_in = -1;
        double sign_in = 1;
        for (int a = 0; a < 3; ++a) {
            double inv = 1.0 / r.direction[a];
            double ta = (min_[a] - r.origin[a]) * inv;
            double tb = (max_[a] - r.origin[a]) * inv;
            double sign = -1;  // entering through the min face has outward normal -axis
            if (inv < 0) {
                std::swap(ta, tb);
                sign = 1;
            }
            if (ta > t0) {
                t0 = ta;
                axis_in = a;
                sign_in = sign;
            }
            t1 = std::min(t1, tb);
            if (t0 > t1) return false;
        }
        double t = t0;
        if (axis_in < 0) {
            // Ray starts inside the box: use the exit point instead.
            t = t1;
            if (!t_range.surrounds(t)) return false;
            Vec3 p = r.at(t);
            Vec3 outward = exit_normal(p);
            rec.t = t;
            rec.p = p;
            rec.set_face_normal(r, outward);
            rec.material = material_.get();
            return true;
        }
        if (!t_range.surrounds(t)) return false;
        Vec3 outward{0, 0, 0};
        outward[axis_in] = sign_in;
        rec.t = t;
        rec.p = r.at(t);
        rec.set_face_normal(r, outward);
        rec.material = material_.get();
        return true;
    }

    bool bounding_box(AABB& box) const override {
        box = AABB(min_, max_).padded(1e-9);
        return true;
    }

    const Point3& min() const { return min_; }
    const Point3& max() const { return max_; }

private:
    Vec3 exit_normal(const Point3& p) const {
        int best = 0;
        double best_d = kInfinityD;
        double sign = 1;
        for (int a = 0; a < 3; ++a) {
            double dmin = std::fabs(p[a] - min_[a]);
            double dmax = std::fabs(p[a] - max_[a]);
            if (dmin < best_d) { best_d = dmin; best = a; sign = -1; }
            if (dmax < best_d) { best_d = dmax; best = a; sign = 1; }
        }
        Vec3 n{0, 0, 0};
        n[best] = sign;
        return n;
    }
    static constexpr double kInfinityD = 1e300;

    Point3 min_, max_;
    std::shared_ptr<Material> material_;
};

}  // namespace prism
