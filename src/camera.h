#pragma once
#include "ray.h"
#include "rng.h"
#include "vec3.h"

namespace prism {

struct CameraSettings {
    Point3 look_from{0, 0, 0};
    Point3 look_at{0, 0, -1};
    Vec3 up{0, 1, 0};
    double vfov_degrees = 40;
    double aperture = 0;        // lens diameter; 0 gives a pinhole
    double focus_distance = -1; // <= 0 means |look_from - look_at|
};

/// Thin-lens perspective camera.
class Camera {
public:
    Camera() : Camera(CameraSettings{}, 16.0 / 9.0) {}
    Camera(const CameraSettings& s, double aspect_ratio);

    /// Ray through film coordinates (s, t) in [0, 1]^2, with t = 0 at the bottom.
    Ray get_ray(double s, double t, Rng& rng) const;

    const CameraSettings& settings() const { return settings_; }
    double aspect_ratio() const { return aspect_; }

private:
    CameraSettings settings_;
    double aspect_;
    Point3 origin_;
    Vec3 horizontal_, vertical_, lower_left_;
    Vec3 u_, v_, w_;
    double lens_radius_;
};

}  // namespace prism
