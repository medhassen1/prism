#pragma once
#include "vec3.h"

namespace prism {

struct Ray {
    Point3 origin;
    Vec3 direction;

    constexpr Ray() = default;
    constexpr Ray(const Point3& o, const Vec3& d) : origin(o), direction(d) {}

    constexpr Point3 at(double t) const { return origin + t * direction; }
};

}  // namespace prism
