#pragma once
#include <memory>

#include "hittable.h"
#include "mat4.h"

namespace prism {

/// Places a shape under an affine transform by moving rays into object space.
class Instance : public Hittable {
public:
    Instance(std::shared_ptr<Hittable> object, const Mat4& to_world)
        : object_(std::move(object)), to_world_(to_world), to_object_(to_world.inverse()) {}

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        // The direction is not renormalised, so t stays valid in both spaces.
        Ray local(to_object_.transform_point(r.origin), to_object_.transform_vector(r.direction));
        if (!object_->hit(local, t_range, rec)) return false;
        rec.p = r.at(rec.t);
        // Normals transform by the inverse transpose.
        Vec3 n = to_object_.transposed().transform_vector(rec.normal);
        n = unit(n);
        rec.set_face_normal(r, rec.front_face ? n : -n);
        return true;
    }

    bool bounding_box(AABB& box) const override {
        AABB local;
        if (!object_->bounding_box(local)) return false;
        AABB out;
        for (int i = 0; i < 8; ++i) {
            Point3 corner{(i & 1) ? local.hi.x : local.lo.x, (i & 2) ? local.hi.y : local.lo.y,
                          (i & 4) ? local.hi.z : local.lo.z};
            out.expand(to_world_.transform_point(corner));
        }
        box = out;
        return true;
    }

private:
    std::shared_ptr<Hittable> object_;
    Mat4 to_world_;
    Mat4 to_object_;
};

}  // namespace prism
