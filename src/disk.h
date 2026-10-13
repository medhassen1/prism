#pragma once
#include <algorithm>
#include <cmath>
#include <memory>

#include "hittable.h"
#include "material.h"

namespace prism {

/// A flat disk (or annulus when `inner_radius` > 0) facing along `normal`.
class Disk : public Hittable {
public:
    Disk(const Point3& center, const Vec3& normal, double radius, std::shared_ptr<Material> mat,
         double inner_radius = 0)
        : center_(center),
          normal_(unit(normal)),
          radius_(radius),
          inner_(inner_radius),
          material_(std::move(mat)) {}

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        double denom = dot(normal_, r.direction);
        if (std::fabs(denom) < 1e-12) return false;
        double t = dot(center_ - r.origin, normal_) / denom;
        if (!t_range.surrounds(t)) return false;
        Point3 p = r.at(t);
        double d2 = (p - center_).length_squared();
        if (d2 > radius_ * radius_ || d2 < inner_ * inner_) return false;
        rec.t = t;
        rec.p = p;
        rec.u = std::sqrt(d2) / radius_;
        rec.v = 0;
        rec.set_face_normal(r, normal_);
        rec.material = material_.get();
        return true;
    }

    bool bounding_box(AABB& box) const override {
        // The disk lies in a plane; a sphere-ish cube of side 2r around the centre is a safe bound,
        // but tightening along the normal keeps the BVH useful for large flat disks.
        Vec3 e{radius_ * std::sqrt(std::max(0.0, 1 - normal_.x * normal_.x)),
               radius_ * std::sqrt(std::max(0.0, 1 - normal_.y * normal_.y)),
               radius_ * std::sqrt(std::max(0.0, 1 - normal_.z * normal_.z))};
        box = AABB(center_ - e, center_ + e).padded(1e-6);
        return true;
    }

private:
    Point3 center_;
    Vec3 normal_;
    double radius_, inner_;
    std::shared_ptr<Material> material_;
};

}  // namespace prism
