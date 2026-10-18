#include "harness.h"
#include "render.h"

using namespace prism;

static constexpr unsigned long long GOLDEN_HASH = 0x659c53b3e6e5ab39ull;
static constexpr unsigned long long GOLDEN_MESH_HASH = 0x10c3fb0b25efcb29ull;

static Scene tiny_scene() {
    return parse_scene(
        "camera from 0 0 3 at 0 0 0 fov 50\n"
        "material glow emissive 2 1 0.5\n"
        "material grey lambertian 0.5 0.5 0.5\n"
        "sphere 0 0 0 1 glow\n"
        "plane 0 -1 0 0 1 0 grey\n");
}

TEST(ray_color_background_on_miss) {
    Scene s = parse_scene("background color 0.1 0.2 0.3\n");
    Rng rng(1);
    CHECK_EQ(ray_color(Ray({0, 0, 0}, {0, 0, -1}), s, 5, rng), Color(0.1, 0.2, 0.3));
}

TEST(ray_color_depth_zero_is_black) {
    Scene s = tiny_scene();
    Rng rng(1);
    CHECK_EQ(ray_color(Ray({0, 0, 3}, {0, 0, -1}), s, 0, rng), Color(0, 0, 0));
}

TEST(ray_color_returns_emission_of_light) {
    Scene s = tiny_scene();
    Rng rng(1);
    // Emissive material never scatters, so the result is exactly its radiance.
    CHECK_EQ(ray_color(Ray({0, 0, 3}, {0, 0, -1}), s, 5, rng), Color(2, 1, 0.5));
}

TEST(ray_color_diffuse_never_exceeds_light_energy) {
    Scene s = tiny_scene();
    Rng rng(4);
    for (int i = 0; i < 300; ++i) {
        Color c = ray_color(Ray({0, -0.5, 3}, unit(Vec3(0, -0.2, -1))), s, 10, rng);
        CHECK(c.x >= 0 && c.y >= 0 && c.z >= 0);
        CHECK(c.x <= 2.0 + 1.0 && c.y <= 1.0 + 1.0);  // light radiance plus sky contribution
    }
}

TEST(render_dimensions_follow_aspect_ratio) {
    Scene s = tiny_scene();
    RenderSettings rs;
    rs.width = 32;
    rs.samples = 1;
    Image img = render(s, rs);
    CHECK_EQ(img.width(), 32);
    CHECK_EQ(img.height(), 18);  // default 16:9
    rs.height = 10;
    CHECK_EQ(render(s, rs).height(), 10);
}

TEST(render_is_deterministic_per_seed) {
    Scene s = tiny_scene();
    RenderSettings rs;
    rs.width = 16;
    rs.height = 9;
    rs.samples = 3;
    rs.seed = 5;
    Image a = render(s, rs), b = render(s, rs);
    CHECK(a.to_rgb8() == b.to_rgb8());
    rs.seed = 6;
    CHECK(a.to_rgb8() != render(s, rs).to_rgb8());
}

TEST(render_reports_progress_for_every_tile) {
    Scene s = tiny_scene();
    RenderSettings rs;
    rs.width = 8;
    rs.height = 5;
    rs.samples = 1;
    rs.tile = 4;  // 8x5 pixels -> a 2x2 grid of tiles
    int calls = 0, last_done = 0, total_seen = 0;
    render(s, rs, [&](int done, int total) {
        ++calls;
        last_done = done;
        total_seen = total;
    });
    CHECK_EQ(calls, 4);
    CHECK_EQ(last_done, 4);
    CHECK_EQ(total_seen, 4);
}

TEST(render_center_pixel_sees_the_light) {
    Scene s = tiny_scene();
    RenderSettings rs;
    rs.width = 21;
    rs.height = 21;
    rs.samples = 4;
    Image img = render(s, rs);
    Color c = img.at(10, 10);
    CHECK_NEAR(c.x, 2.0, 1e-9);
    CHECK_NEAR(c.y, 1.0, 1e-9);
}

TEST(resolve_settings_prefers_cli_over_scene) {
    Scene s = parse_scene("image 800 400\nsamples 99\ndepth 11\n");
    RenderSettings req;
    req.width = 100;
    req.samples = 7;
    req.max_depth = 3;
    RenderSettings fromfile = resolve_settings(s, req, false, false, false);
    CHECK_EQ(fromfile.width, 800);
    CHECK_EQ(fromfile.height, 400);
    CHECK_EQ(fromfile.samples, 99);
    CHECK_EQ(fromfile.max_depth, 11);
    RenderSettings fromcli = resolve_settings(s, req, true, true, true);
    CHECK_EQ(fromcli.width, 100);
    CHECK_EQ(fromcli.samples, 7);
    CHECK_EQ(fromcli.max_depth, 3);
}

TEST(golden_image_checksum) {
    // A fixed seed at tiny resolution pins down the whole pipeline: RNG, camera,
    // shapes, materials, tone mapping. If this changes on purpose, update the hash.
    Scene s = load_scene(std::string(PRISM_SOURCE_DIR) + "/scenes/spheres.scene");
    RenderSettings rs;
    rs.width = 32;
    rs.height = 18;
    rs.samples = 4;
    rs.max_depth = 8;
    rs.seed = 2024;
    Image img = render(s, rs);
    uint64_t h = fnv1a64(img.to_rgb8());
    if (h != GOLDEN_HASH) {
        std::cerr << "golden hash is now 0x" << std::hex << h << std::dec << "\n";
    }
    CHECK_EQ(h, uint64_t(GOLDEN_HASH));
}

TEST(golden_image_checksum_for_the_mesh_scene) {
    // Pins the mesh pipeline: icosphere/torus/grid generators, smooth shading, instancing and the
    // BVHs. Results depend on libm's sin/cos/atan2 being correctly rounded the same way, so a
    // different platform may legitimately produce a different hash; regenerate it from the message
    // below after confirming the image still looks right (docs/CONTRIBUTING notes the procedure).
    Scene s = load_scene(std::string(PRISM_SOURCE_DIR) + "/scenes/meshes.scene");
    RenderSettings rs;
    rs.width = 32;
    rs.height = 18;
    rs.samples = 2;
    rs.max_depth = 6;
    rs.seed = 77;
    Image img = render(s, rs);
    uint64_t h = fnv1a64(img.to_rgb8());
    if (h != GOLDEN_MESH_HASH) {
        std::cerr << "mesh golden hash is now 0x" << std::hex << h << std::dec << "\n";
    }
    CHECK_EQ(h, uint64_t(GOLDEN_MESH_HASH));
}
