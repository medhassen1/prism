#pragma once
#include <cmath>
#include <memory>

#include "hittable.h"
#include "material.h"

namespace prism {

class Sphere : public Hittable {
public:
    Sphere(const Point3& center, double radius, std::shared_ptr<Material> mat)
        : center_(center), radius_(std::fmax(0, radius)), material_(std::move(mat)) {}

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        Vec3 oc = center_ - r.origin;
        double a = r.direction.length_squared();
        double h = dot(r.direction, oc);
        double c = oc.length_squared() - radius_ * radius_;
        double disc = h * h - a * c;
        if (disc < 0) return false;
        double sq = std::sqrt(disc);
        double root = (h - sq) / a;
        if (!t_range.surrounds(root)) {
            root = (h + sq) / a;
            if (!t_range.surrounds(root)) return false;
        }
        rec.t = root;
        rec.p = r.at(root);
        Vec3 outward = (rec.p - center_) / radius_;
        rec.set_face_normal(r, outward);
        uv(outward, rec.u, rec.v);
        rec.material = material_.get();
        return true;
    }

    bool bounding_box(AABB& box) const override {
        Vec3 r(radius_, radius_, radius_);
        box = AABB(center_ - r, center_ + r);
        return true;
    }

    const Point3& center() const { return center_; }
    double radius() const { return radius_; }

private:
    static void uv(const Vec3& p, double& u, double& v) {
        double theta = std::acos(-p.y);
        double phi = std::atan2(-p.z, p.x) + kPi;
        u = phi / (2 * kPi);
        v = theta / kPi;
    }

    Point3 center_;
    double radius_;
    std::shared_ptr<Material> material_;
};

}  // namespace prism
