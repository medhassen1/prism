#include "camera.h"

#include <cmath>

#include "interval.h"

namespace prism {

Camera::Camera(const CameraSettings& s, double aspect_ratio) : settings_(s), aspect_(aspect_ratio) {
    double focus = s.focus_distance > 0 ? s.focus_distance : (s.look_from - s.look_at).length();
    double theta = degrees_to_radians(s.vfov_degrees);
    double h = std::tan(theta / 2);
    double viewport_h = 2 * h;
    double viewport_w = aspect_ratio * viewport_h;

    w_ = unit(s.look_from - s.look_at);
    u_ = unit(cross(s.up, w_));
    v_ = cross(w_, u_);

    origin_ = s.look_from;
    horizontal_ = focus * viewport_w * u_;
    vertical_ = focus * viewport_h * v_;
    lower_left_ = origin_ - horizontal_ / 2 - vertical_ / 2 - focus * w_;
    lens_radius_ = s.aperture / 2;
}

Ray Camera::get_ray(double s, double t, Rng& rng) const {
    Vec3 offset{0, 0, 0};
    if (lens_radius_ > 0) {
        Vec3 rd = lens_radius_ * rng.in_unit_disk();
        offset = u_ * rd.x + v_ * rd.y;
    }
    Point3 origin = origin_ + offset;
    return Ray(origin, lower_left_ + s * horizontal_ + t * vertical_ - origin);
}

}  // namespace prism
