#include <cmath>

#include "harness.h"
#include "render.h"

using namespace prism;

namespace {

const char* kFloor =
    "background color 0 0 0\n"
    "material grey lambertian 0.5 0.5 0.5\n"
    "plane 0 0 0 0 1 0 grey\n";

Color average(const Scene& s, const Ray& ray, int n, uint64_t seed, int depth = 6) {
    Rng rng(seed);
    Color sum{0, 0, 0};
    for (int i = 0; i < n; ++i) sum += ray_color(ray, s, depth, rng);
    return sum / n;
}

const Ray kDown({0, 1, 0}, {0, -1, 0});

}  // namespace

TEST(point_light_direct_lighting_matches_the_analytic_value) {
    Scene s = parse_scene(std::string(kFloor) + "light point 0 2 0 8 8 8\n");
    Rng rng(1);
    Color c = ray_color(kDown, s, 4, rng);
    // albedo / pi * intensity / distance^2 * cos(0)
    double expected = 0.5 / kPi * 8.0 / 4.0;
    CHECK_NEAR(c.x, expected, 1e-9);
    CHECK_NEAR(c.y, expected, 1e-9);
}

TEST(point_light_obeys_the_cosine_law) {
    Scene s = parse_scene(std::string(kFloor) + "light point 2 2 0 8 8 8\n");
    Rng rng(1);
    Color c = ray_color(Ray({2, 1, 0}, {0, -1, 0}), s, 4, rng);
    CHECK_NEAR(c.x, 0.5 / kPi * 8.0 / 4.0, 1e-9);  // light directly overhead
    Color off = ray_color(Ray({0, 1, 0}, {0, -1, 0}), s, 4, rng);
    double d2 = 8.0, cos_theta = 2.0 / std::sqrt(d2);
    CHECK_NEAR(off.x, 0.5 / kPi * 8.0 / d2 * cos_theta, 1e-9);
}

TEST(blockers_cast_shadows) {
    Scene lit = parse_scene(std::string(kFloor) + "light point 0 4 0 8 8 8\n");
    Scene shadowed = parse_scene(std::string(kFloor) + "light point 0 4 0 8 8 8\nsphere 0 2 0 0.5 grey\n");
    Rng rng(1);
    CHECK(ray_color(Ray({0, 1, 0}, {0, -1, 0}), lit, 2, rng).x > 0.05);  // analytic value is about 0.0796
    CHECK_NEAR(ray_color(Ray({0, 1, 0}, {0, -1, 0}), shadowed, 2, rng).x, 0.0, 1e-12);
}

TEST(spot_light_lights_only_its_cone) {
    Scene s = parse_scene(std::string(kFloor) + "light spot 0 3 0 0 0 0 9 9 9 10 20\n");
    Rng rng(1);
    CHECK(ray_color(kDown, s, 3, rng).x > 0.1);
    CHECK_NEAR(ray_color(Ray({5, 1, 0}, {0, -1, 0}), s, 3, rng).x, 0.0, 1e-12);
}

TEST(light_behind_the_surface_adds_nothing) {
    Scene s = parse_scene(std::string(kFloor) + "light point 0 -2 0 8 8 8\n");
    Rng rng(1);
    CHECK_NEAR(ray_color(kDown, s, 3, rng).x, 0.0, 1e-12);
}

TEST(area_light_irradiance_matches_the_small_source_approximation) {
    Scene s = parse_scene(std::string(kFloor) + "light area -0.1 4 -0.1 0.2 0 0 0 0 0.2 10 10 10\n");
    Color c = average(s, kDown, 20000, 3, 3);
    double expected = 0.5 / kPi * 10.0 * 0.04 / 16.0;
    CHECK_NEAR(c.x, expected, expected * 0.03);
}

TEST(area_light_is_visible_to_camera_rays_and_mirrors) {
    Scene s = parse_scene(
        "background color 0 0 0\n"
        "light area -1 3 -1 2 0 0 0 0 2 5 4 3\n");
    Rng rng(1);
    CHECK_EQ(ray_color(Ray({0, 0, 0}, {0, 1, 0}), s, 3, rng), Color(5, 4, 3));
    Scene m = parse_scene(
        "background color 0 0 0\n"
        "material mirror metal 1 1 1 0\n"
        "plane 0 0 0 0 1 0 mirror\n"
        "light area -1 3 -1 2 0 0 0 0 2 5 4 3\n");
    // A perfect mirror reflecting straight up shows the emitter at full strength.
    CHECK_EQ(ray_color(Ray({0, 1, 0}, {0, -1, 0}), m, 4, rng), Color(5, 4, 3));
}

TEST(explicit_sampling_agrees_with_plain_path_tracing) {
    // The same emitter as a sampled light and as an ordinary emissive quad must give the same
    // average brightness: the sampled one must not be counted twice.
    Scene sampled = parse_scene(std::string(kFloor) + "light area -0.5 3 -0.5 1 0 0 0 0 1 6 6 6\n");
    Scene plain = parse_scene(std::string(kFloor) +
                              "material glow emissive 6 6 6\nquad -0.5 3 -0.5 1 0 0 0 0 1 glow\n");
    Color a = average(sampled, kDown, 60000, 5, 4);
    Color b = average(plain, kDown, 60000, 6, 4);
    CHECK_NEAR(a.x, b.x, a.x * 0.06);
}

TEST(russian_roulette_keeps_the_estimate_unbiased) {
    // A hollow white box lit by an emissive ceiling: long paths survive roulette.
    const char* room =
        "background color 0 0 0\n"
        "material wall lambertian 0.8 0.8 0.8\n"
        "material glow emissive 1 1 1\n"
        "box -2 -2 -2 2 -1.9 2 wall\n"
        "box -2 1.9 -2 2 2 2 glow\n"
        "box -2 -2 -2 -1.9 2 2 wall\n"
        "box 1.9 -2 -2 2 2 2 wall\n"
        "box -2 -2 -2 2 2 -1.9 wall\n"
        "box -2 -2 1.9 2 2 2 wall\n";
    Scene s = parse_scene(room);
    Color shallow = average(s, Ray({0, 0, 0}, {0, -1, 0}), 8000, 1, 3);
    Color deep = average(s, Ray({0, 0, 0}, {0, -1, 0}), 8000, 2, 40);
    CHECK(deep.x > shallow.x);  // more bounces gather more light
    CHECK(deep.x < 1.0);        // but energy is conserved: albedo < 1 inside a lit box
    CHECK(std::isfinite(deep.x));
}

TEST(depth_limits_the_number_of_bounces) {
    Scene s = parse_scene(std::string(kFloor) + "light point 0 2 0 8 8 8\n");
    Rng rng(1);
    CHECK_EQ(ray_color(kDown, s, 0, rng), Color(0, 0, 0));
    CHECK(ray_color(kDown, s, 1, rng).x > 0.1);  // one bounce is enough for direct light
}

TEST(light_commands_report_bad_input_with_line_numbers) {
    auto err = [](const std::string& text) {
        try {
            parse_scene(text);
        } catch (const SceneError& e) {
            return std::string(e.what());
        }
        return std::string();
    };
    CHECK(err("light torch 1 2 3\n").find("unknown light kind 'torch'") != std::string::npos);
    CHECK(err("\nlight spot 0 0 0 0 0 0 1 1 1 10 20\n").find("line 2") != std::string::npos);
    CHECK(err("light spot 0 0 0 0 1 0 1 1 1 30 20\n").find("inner <= outer") != std::string::npos);
    CHECK(err("light area 0 0 0 1 0 0 2 0 0 1 1 1\n").find("parallel") != std::string::npos);
    CHECK(err("light point 0 0 0 1 1\n").find("expected") != std::string::npos);
}
