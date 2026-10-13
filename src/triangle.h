#pragma once
#include <cmath>
#include <memory>

#include "hittable.h"
#include "material.h"

namespace prism {

/// Moller-Trumbore ray/triangle intersection, double sided.
class Triangle : public Hittable {
public:
    Triangle(const Point3& a, const Point3& b, const Point3& c, std::shared_ptr<Material> mat)
        : a_(a), e1_(b - a), e2_(c - a), material_(std::move(mat)) {
        normal_ = unit(cross(e1_, e2_));
    }

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        Vec3 p = cross(r.direction, e2_);
        double det = dot(e1_, p);
        if (std::fabs(det) < 1e-12) return false;
        double inv = 1.0 / det;
        Vec3 s = r.origin - a_;
        double u = dot(s, p) * inv;
        if (u < 0 || u > 1) return false;
        Vec3 q = cross(s, e1_);
        double v = dot(r.direction, q) * inv;
        if (v < 0 || u + v > 1) return false;
        double t = dot(e2_, q) * inv;
        if (!t_range.surrounds(t)) return false;
        rec.t = t;
        rec.p = r.at(t);
        rec.u = u;
        rec.v = v;
        rec.set_face_normal(r, normal_);
        rec.material = material_.get();
        return true;
    }

    bool bounding_box(AABB& box) const override {
        AABB b;
        b.expand(a());
        b.expand(this->b());
        b.expand(c());
        box = b.padded(1e-6);  // keep axis-aligned triangles from collapsing to zero thickness
        return true;
    }

    const Vec3& normal() const { return normal_; }
    Point3 a() const { return a_; }
    Point3 b() const { return a_ + e1_; }
    Point3 c() const { return a_ + e2_; }

private:
    Point3 a_;
    Vec3 e1_, e2_, normal_;
    std::shared_ptr<Material> material_;
};

}  // namespace prism
