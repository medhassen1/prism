#include "camera.h"
#include "harness.h"
#include "interval.h"

using namespace prism;

TEST(camera_center_ray_points_at_target) {
    CameraSettings s;
    s.look_from = {0, 0, 5};
    s.look_at = {0, 0, 0};
    Camera cam(s, 1.0);
    Rng rng(1);
    Ray r = cam.get_ray(0.5, 0.5, rng);
    CHECK_EQ(r.origin, Vec3(0, 0, 5));
    Vec3 d = unit(r.direction);
    CHECK_NEAR(d.x, 0.0, 1e-12);
    CHECK_NEAR(d.y, 0.0, 1e-12);
    CHECK_NEAR(d.z, -1.0, 1e-12);
}

TEST(camera_corner_rays_match_field_of_view) {
    CameraSettings s;
    s.look_from = {0, 0, 0};
    s.look_at = {0, 0, -1};
    s.vfov_degrees = 90;
    Camera cam(s, 1.0);
    Rng rng(1);
    // With a 90 degree vertical fov the top edge ray sits at 45 degrees.
    Ray top = cam.get_ray(0.5, 1.0, rng);
    CHECK_NEAR(unit(top.direction).y, std::sin(kPi / 4), 1e-12);
    Ray left = cam.get_ray(0.0, 0.5, rng);
    CHECK(left.direction.x < 0);
    Ray bottom = cam.get_ray(0.5, 0.0, rng);
    CHECK(bottom.direction.y < 0);
}

TEST(camera_aspect_ratio_widens_horizontal_view) {
    CameraSettings s;
    s.vfov_degrees = 60;
    Camera narrow(s, 1.0), wide(s, 2.0);
    Rng rng(1);
    double nx = narrow.get_ray(1.0, 0.5, rng).direction.x;
    double wx = wide.get_ray(1.0, 0.5, rng).direction.x;
    CHECK_NEAR(wx, 2 * nx, 1e-12);
}

TEST(camera_pinhole_origin_is_fixed_and_lens_jitters_origin) {
    CameraSettings pin;
    pin.look_from = {1, 2, 3};
    Camera a(pin, 1.0);
    Rng rng(5);
    for (int i = 0; i < 20; ++i) CHECK_EQ(a.get_ray(0.3, 0.7, rng).origin, Vec3(1, 2, 3));

    CameraSettings lens = pin;
    lens.aperture = 1.0;
    Camera b(lens, 1.0);
    bool moved = false;
    for (int i = 0; i < 20; ++i) {
        Vec3 o = b.get_ray(0.3, 0.7, rng).origin;
        CHECK((o - Vec3(1, 2, 3)).length() <= 0.5 + 1e-12);
        if (o != Vec3(1, 2, 3)) moved = true;
    }
    CHECK(moved);
}

TEST(camera_lens_rays_converge_on_focal_plane) {
    CameraSettings s;
    s.look_from = {0, 0, 0};
    s.look_at = {0, 0, -4};
    s.aperture = 0.8;
    s.focus_distance = 4;
    Camera cam(s, 1.0);
    Rng rng(11);
    for (int i = 0; i < 50; ++i) {
        Ray r = cam.get_ray(0.5, 0.5, rng);
        // the centre ray always crosses the focus point regardless of lens sample
        double t = (-4 - r.origin.z) / r.direction.z;
        Vec3 p = r.at(t);
        CHECK_NEAR(p.x, 0.0, 1e-9);
        CHECK_NEAR(p.y, 0.0, 1e-9);
    }
}

TEST(camera_default_focus_is_distance_to_target) {
    CameraSettings s;
    s.look_from = {0, 0, 10};
    s.look_at = {0, 0, 0};
    Camera cam(s, 1.0);
    Rng rng(1);
    Ray r = cam.get_ray(0.5, 0.5, rng);
    CHECK_NEAR(r.direction.length(), 10.0, 1e-9);
}
