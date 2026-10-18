#pragma once
#include <memory>

#include "color.h"
#include "rng.h"
#include "vec3.h"

namespace prism {

/// One sampled connection from a surface point to a light.
struct LightSample {
    Vec3 to_light;      // unit vector from the surface point towards the light
    double distance;    // distance to the sampled point; shadow rays stop just short of it
    Color radiance;     // light arriving at the point, including falloff and geometry terms,
                        // but not the surface's cosine or reflectance
};

/// A light the path tracer samples explicitly (next-event estimation).
class Light {
public:
    virtual ~Light() = default;
    /// Choose a point on the light as seen from `from`. Returns false when the light does not
    /// reach that point (behind a spot light's cone, edge-on area light, ...).
    virtual bool sample(const Point3& from, Rng& rng, LightSample& out) const = 0;
};

/// An infinitely small light of the given radiant intensity; falls off with distance squared.
class PointLight : public Light {
public:
    PointLight(const Point3& position, const Color& intensity) : position_(position), intensity_(intensity) {}
    bool sample(const Point3& from, Rng& rng, LightSample& out) const override;
    const Point3& position() const { return position_; }

private:
    Point3 position_;
    Color intensity_;
};

/// A point light restricted to a cone. Full strength inside `inner_degrees`, fading smoothly to
/// zero at `outer_degrees` from the axis.
class SpotLight : public Light {
public:
    SpotLight(const Point3& position, const Point3& target, const Color& intensity, double inner_degrees,
              double outer_degrees);
    bool sample(const Point3& from, Rng& rng, LightSample& out) const override;
    /// The cone factor in [0, 1] for a direction leaving the light.
    double falloff(const Vec3& direction_from_light) const;

private:
    Point3 position_;
    Vec3 axis_;
    Color intensity_;
    double cos_inner_, cos_outer_;
};

/// A one-or-two-sided parallelogram emitting `radiance`; sampled uniformly by area.
class QuadLight : public Light {
public:
    QuadLight(const Point3& corner, const Vec3& edge_u, const Vec3& edge_v, const Color& radiance);
    bool sample(const Point3& from, Rng& rng, LightSample& out) const override;
    double area() const { return area_; }
    const Vec3& normal() const { return normal_; }

private:
    Point3 corner_;
    Vec3 u_, v_, normal_;
    double area_;
    Color radiance_;
};

}  // namespace prism
