#pragma once
#include <cmath>
#include <memory>

#include "hittable.h"
#include "material.h"

namespace prism {

/// An infinite plane through `point` with the given normal.
class Plane : public Hittable {
public:
    Plane(const Point3& point, const Vec3& normal, std::shared_ptr<Material> mat)
        : point_(point), normal_(unit(normal)), material_(std::move(mat)) {}

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        double denom = dot(normal_, r.direction);
        if (std::fabs(denom) < 1e-12) return false;
        double t = dot(point_ - r.origin, normal_) / denom;
        if (!t_range.surrounds(t)) return false;
        rec.t = t;
        rec.p = r.at(t);
        rec.set_face_normal(r, normal_);
        // Planar UVs from two axes spanning the plane.
        Vec3 axis = std::fabs(normal_.y) < 0.9 ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
        Vec3 s = unit(cross(axis, normal_));
        Vec3 tt = cross(normal_, s);
        Vec3 d = rec.p - point_;
        rec.u = dot(d, s);
        rec.v = dot(d, tt);
        rec.material = material_.get();
        return true;
    }

private:
    Point3 point_;
    Vec3 normal_;
    std::shared_ptr<Material> material_;
};

}  // namespace prism
