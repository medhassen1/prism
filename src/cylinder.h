#pragma once
#include <cmath>
#include <memory>

#include "hittable.h"
#include "material.h"

namespace prism {

/// A cylinder whose axis is parallel to +Y. Rotate it with an Instance.
class Cylinder : public Hittable {
public:
    Cylinder(const Point3& base_center, double radius, double height, bool capped,
             std::shared_ptr<Material> mat)
        : c_(base_center), radius_(radius), height_(height), capped_(capped), material_(std::move(mat)) {}

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        double best_t = t_range.max;
        Vec3 best_n{0, 0, 0};
        bool found = false;
        auto consider = [&](double t, const Vec3& outward) {
            if (t_range.surrounds(t) && t < best_t) {
                best_t = t;
                best_n = outward;
                found = true;
            }
        };

        // Side wall: solve in the XZ plane.
        double dx = r.direction.x, dz = r.direction.z;
        double ox = r.origin.x - c_.x, oz = r.origin.z - c_.z;
        double a = dx * dx + dz * dz;
        if (a > 1e-12) {
            double hb = ox * dx + oz * dz;
            double cc = ox * ox + oz * oz - radius_ * radius_;
            double disc = hb * hb - a * cc;
            if (disc >= 0) {
                double sq = std::sqrt(disc);
                for (double t : {(-hb - sq) / a, (-hb + sq) / a}) {
                    double y = r.origin.y + t * r.direction.y - c_.y;
                    if (y >= 0 && y <= height_) {
                        Vec3 p = r.at(t);
                        consider(t, Vec3((p.x - c_.x) / radius_, 0, (p.z - c_.z) / radius_));
                    }
                }
            }
        }

        // End caps.
        if (capped_ && std::fabs(r.direction.y) > 1e-12) {
            for (int top = 0; top < 2; ++top) {
                double plane_y = c_.y + (top ? height_ : 0.0);
                double t = (plane_y - r.origin.y) / r.direction.y;
                Vec3 p = r.at(t);
                double rx = p.x - c_.x, rz = p.z - c_.z;
                if (rx * rx + rz * rz <= radius_ * radius_) consider(t, Vec3(0, top ? 1 : -1, 0));
            }
        }

        if (!found) return false;
        rec.t = best_t;
        rec.p = r.at(best_t);
        rec.u = std::atan2(rec.p.z - c_.z, rec.p.x - c_.x) / (2 * kPi) + 0.5;
        rec.v = (rec.p.y - c_.y) / height_;
        rec.set_face_normal(r, best_n);
        rec.material = material_.get();
        return true;
    }

    bool bounding_box(AABB& box) const override {
        box = AABB(Point3(c_.x - radius_, c_.y, c_.z - radius_),
                   Point3(c_.x + radius_, c_.y + height_, c_.z + radius_))
                  .padded(1e-9);
        return true;
    }

private:
    Point3 c_;
    double radius_, height_;
    bool capped_;
    std::shared_ptr<Material> material_;
};

}  // namespace prism
