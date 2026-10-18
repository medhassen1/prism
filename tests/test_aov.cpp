#include "harness.h"
#include "render.h"

using namespace prism;

namespace {

Scene aov_scene() {
    return parse_scene(
        "background color 0.2 0.3 0.4\n"
        "camera from 0 2 2 at 0 0.8 -4 fov 50\n"
        "material red lambertian 0.8 0.1 0.1\n"
        "material mirror metal 0.9 0.9 0.9 0\n"
        "material glass dielectric 1.5\n"
        "material glow emissive 4 4 4\n"
        "plane 0 0 0 0 1 0 red\n"
        "sphere 0 1 -4 1 mirror\n"
        "sphere 3 1 -4 1 glass\n"
        "sphere -3 1 -4 1 glow\n");
}

}  // namespace

TEST(aov_of_a_diffuse_hit_has_albedo_normal_and_depth) {
    Scene s = aov_scene();
    Rng rng(1);
    Aov a;
    ray_color(Ray({0, 2, 0}, {0, -1, 0}), s, 3, rng, &a);
    CHECK_EQ(a.albedo, Color(0.8, 0.1, 0.1));
    CHECK_EQ(a.normal, Vec3(0, 1, 0));
    CHECK_NEAR(a.depth, 2.0, 1e-9);
}

TEST(aov_of_a_miss_is_the_background_with_no_normal) {
    Scene s = aov_scene();
    Rng rng(1);
    Aov a;
    ray_color(Ray({0, 2, 0}, {0, 1, 0}), s, 3, rng, &a);
    CHECK_EQ(a.albedo, Color(0.2, 0.3, 0.4));
    CHECK_EQ(a.normal, Vec3(0, 0, 0));
    CHECK_EQ(a.depth, kMissDepth);
}

TEST(aov_of_other_materials) {
    Scene s = aov_scene();
    Rng rng(1);
    Aov a;
    ray_color(Ray({0, 1, 0}, {0, 0, -1}), s, 3, rng, &a);  // mirror sphere
    CHECK_EQ(a.albedo, Color(0.9, 0.9, 0.9));
    CHECK_NEAR(a.depth, 3.0, 1e-9);
    ray_color(Ray({3, 1, 0}, {0, 0, -1}), s, 3, rng, &a);  // glass
    CHECK_EQ(a.albedo, Color(1, 1, 1));
    ray_color(Ray({-3, 1, 0}, {0, 0, -1}), s, 3, rng, &a);  // emitter
    CHECK_EQ(a.albedo, Color(1, 1, 1));
    CHECK(a.normal.z > 0.9);
}

TEST(aov_records_only_the_first_hit_not_later_bounces) {
    Scene s = aov_scene();
    Rng rng(2);
    Aov a;
    // A ray bouncing off the mirror must keep the mirror's data even though it later meets the floor.
    ray_color(Ray({0, 1, 0}, {0, 0, -1}), s, 6, rng, &a);
    CHECK_EQ(a.albedo, Color(0.9, 0.9, 0.9));
}

TEST(aov_pointer_does_not_change_the_radiance) {
    Scene s = aov_scene();
    Rng r1(5), r2(5);
    Aov a;
    Ray ray({0, 2, 1}, unit(Vec3(0.1, -1, -0.3)));
    Color with = ray_color(ray, s, 5, r1, &a);
    Color without = ray_color(ray, s, 5, r2);
    CHECK_EQ(with, without);
}

TEST(render_collects_averaged_buffers_when_asked) {
    Scene s = aov_scene();
    RenderSettings rs;
    rs.width = 24;
    rs.height = 14;
    rs.samples = 8;
    rs.seed = 3;
    rs.collect_aov = true;
    rs.threads = 2;
    RenderResult r = render_passes(s, rs);
    CHECK_EQ(r.aov.width, 24);
    CHECK_EQ(r.aov.albedo.size(), size_t(24 * 14));
    // Top row is sky; bottom row is floor.
    size_t top = r.aov.index(12, 0), bottom = r.aov.index(12, 13);
    CHECK(r.aov.depth[top] > 1000);
    CHECK(r.aov.depth[bottom] < 100);
    CHECK(r.aov.normal[bottom].y > 0.9);
    CHECK(r.aov.albedo[bottom].x > r.aov.albedo[bottom].y);
    CHECK(r.aov.normal[top].length() < 1e-9);
}

TEST(buffers_are_empty_unless_requested) {
    Scene s = aov_scene();
    RenderSettings rs;
    rs.width = 8;
    rs.height = 4;
    rs.samples = 1;
    CHECK(render_passes(s, rs).aov.empty());
}

TEST(aov_buffers_are_identical_across_thread_counts) {
    Scene s = aov_scene();
    RenderSettings rs;
    rs.width = 30;
    rs.height = 17;
    rs.samples = 3;
    rs.tile = 8;
    rs.collect_aov = true;
    rs.threads = 1;
    RenderResult a = render_passes(s, rs);
    rs.threads = 5;
    RenderResult b = render_passes(s, rs);
    CHECK(a.aov.depth == b.aov.depth);
    bool same = true;
    for (size_t i = 0; i < a.aov.albedo.size(); ++i)
        if (!(a.aov.albedo[i] == b.aov.albedo[i]) || !(a.aov.normal[i] == b.aov.normal[i])) same = false;
    CHECK(same);
}
