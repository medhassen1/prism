#include "light.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "interval.h"

namespace prism {

namespace {
// Lights closer than this are treated as touching the surface; avoids a 1/d^2 blow-up.
constexpr double kMinDistance = 1e-3;
}  // namespace

bool PointLight::sample(const Point3& from, Rng&, LightSample& out) const {
    Vec3 d = position_ - from;
    double dist2 = std::max(d.length_squared(), kMinDistance * kMinDistance);
    double dist = std::sqrt(dist2);
    out.to_light = d / dist;
    out.distance = dist;
    out.radiance = intensity_ / dist2;
    return true;
}

SpotLight::SpotLight(const Point3& position, const Point3& target, const Color& intensity, double inner_degrees,
                     double outer_degrees)
    : position_(position), intensity_(intensity) {
    Vec3 axis = target - position;
    if (axis.near_zero()) throw std::invalid_argument("spot light target must differ from its position");
    if (inner_degrees < 0 || outer_degrees <= 0 || outer_degrees > 180 || inner_degrees > outer_degrees) {
        throw std::invalid_argument("spot light needs 0 <= inner <= outer <= 180 degrees");
    }
    axis_ = unit(axis);
    cos_inner_ = std::cos(degrees_to_radians(inner_degrees));
    cos_outer_ = std::cos(degrees_to_radians(outer_degrees));
}

double SpotLight::falloff(const Vec3& direction_from_light) const {
    double c = dot(unit(direction_from_light), axis_);
    if (c >= cos_inner_) return 1.0;
    if (c <= cos_outer_) return 0.0;
    double t = (c - cos_outer_) / (cos_inner_ - cos_outer_);
    return t * t * (3 - 2 * t);  // smoothstep
}

bool SpotLight::sample(const Point3& from, Rng&, LightSample& out) const {
    Vec3 d = position_ - from;
    double dist2 = std::max(d.length_squared(), kMinDistance * kMinDistance);
    double dist = std::sqrt(dist2);
    double f = falloff(-d);
    if (f <= 0) return false;
    out.to_light = d / dist;
    out.distance = dist;
    out.radiance = intensity_ * (f / dist2);
    return true;
}

QuadLight::QuadLight(const Point3& corner, const Vec3& edge_u, const Vec3& edge_v, const Color& radiance)
    : corner_(corner), u_(edge_u), v_(edge_v), radiance_(radiance) {
    Vec3 n = cross(edge_u, edge_v);
    area_ = n.length();
    if (area_ <= 1e-12) throw std::invalid_argument("area light edges must not be parallel or zero");
    normal_ = n / area_;
}

bool QuadLight::sample(const Point3& from, Rng& rng, LightSample& out) const {
    Point3 on_light = corner_ + rng.uniform() * u_ + rng.uniform() * v_;
    Vec3 d = on_light - from;
    double dist2 = d.length_squared();
    if (dist2 < kMinDistance * kMinDistance) return false;
    double dist = std::sqrt(dist2);
    Vec3 dir = d / dist;
    double cos_light = std::fabs(dot(normal_, dir));  // emits from both faces, like the Emissive shape
    if (cos_light < 1e-9) return false;
    out.to_light = dir;
    out.distance = dist;
    out.radiance = radiance_ * (cos_light * area_ / dist2);
    return true;
}

}  // namespace prism
