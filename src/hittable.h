#pragma once
#include <memory>

#include "aabb.h"
#include "interval.h"
#include "ray.h"
#include "vec3.h"

namespace prism {

class Material;

struct HitRecord {
    Point3 p;
    Vec3 normal;  // always points against the incoming ray
    double t = 0;
    double u = 0, v = 0;
    bool front_face = true;
    const Material* material = nullptr;

    void set_face_normal(const Ray& r, const Vec3& outward) {
        front_face = dot(r.direction, outward) < 0;
        normal = front_face ? outward : -outward;
    }
};

class Hittable {
public:
    virtual ~Hittable() = default;
    virtual bool hit(const Ray& r, Interval t_range, HitRecord& rec) const = 0;

    /// Fill `box` with a world-space bound and return true. Unbounded shapes
    /// (infinite planes) keep the default and return false.
    virtual bool bounding_box(AABB& box) const {
        (void)box;
        return false;
    }
};

}  // namespace prism
