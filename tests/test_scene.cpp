#include "harness.h"
#include "scene.h"

using namespace prism;

static const char* kBase =
    "material m lambertian 0.5 0.5 0.5\n";

static bool throws_with(const std::string& text, const std::string& needle, int line = -1) {
    try {
        parse_scene(text);
    } catch (const SceneError& e) {
        if (line >= 0 && e.line() != line) return false;
        return std::string(e.what()).find(needle) != std::string::npos;
    }
    return false;
}

TEST(scene_parses_settings_and_camera) {
    Scene s = parse_scene(
        "image 640 360\nsamples 12\ndepth 7\ntonemap aces\n"
        "camera from 1 2 3 at 0 0 0 up 0 0 1 fov 55 aperture 0.2 focus 4\n");
    CHECK_EQ(s.width, 640);
    CHECK_EQ(s.height, 360);
    CHECK_EQ(s.samples, 12);
    CHECK_EQ(s.max_depth, 7);
    CHECK(s.tone_map == ToneMap::kAces);
    CHECK_EQ(s.camera.look_from, Vec3(1, 2, 3));
    CHECK_EQ(s.camera.up, Vec3(0, 0, 1));
    CHECK_EQ(s.camera.vfov_degrees, 55.0);
    CHECK_EQ(s.camera.aperture, 0.2);
    CHECK_EQ(s.camera.focus_distance, 4.0);
}

TEST(scene_comments_blank_lines_and_defaults) {
    Scene s = parse_scene("# nothing but comments\n\n   \n  # indented comment\n");
    CHECK_EQ(s.world.size(), size_t(0));
    CHECK_EQ(s.width, 0);
    CHECK(s.background.sky);
}

TEST(scene_builds_all_shapes) {
    std::string text = std::string(kBase) +
        "sphere 0 0 -3 1 m\n"
        "plane 0 -1 0  0 1 0 m\n"
        "triangle 0 0 0  1 0 0  0 1 0 m\n"
        "box -1 -1 -1  1 1 1 m\n"
        "quad 0 0 0  1 0 0  0 1 0 m\n";
    Scene s = parse_scene(text);
    CHECK_EQ(s.world.size(), size_t(5));
    HitRecord rec;
    CHECK(s.world.hit(Ray({0, 0, 0}, {0, 0, -1}), Interval(0.001, kInfinity), rec));
}

TEST(scene_materials_are_registered) {
    Scene s = parse_scene(
        "material a lambertian 1 0 0\nmaterial b metal 1 1 1 0.2\n"
        "material c dielectric 1.33\nmaterial d emissive 5 5 5\n");
    CHECK_EQ(s.materials.size(), size_t(4));
    HitRecord rec;
    CHECK_EQ(s.materials["d"]->emitted(rec), Color(5, 5, 5));
}

TEST(scene_modifiers_transform_objects) {
    Scene s = parse_scene(std::string(kBase) + "sphere 0 0 0 1 m translate 0 0 -10\n");
    HitRecord rec;
    CHECK(s.world.hit(Ray({0, 0, 0}, {0, 0, -1}), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.t, 9.0, 1e-9);
    Scene r = parse_scene(std::string(kBase) + "box -1 -1 -1 1 1 1 m rotate_y 45\n");
    CHECK(r.world.hit(Ray({5, 0, 0}, {-1, 0, 0}), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.p.x, std::sqrt(2.0), 1e-9);
}

TEST(scene_backgrounds) {
    Scene flat = parse_scene("background color 0.1 0.2 0.3\n");
    CHECK(!flat.background.sky);
    CHECK_EQ(flat.background.sample({0, 1, 0}), Color(0.1, 0.2, 0.3));
    Scene grad = parse_scene("background gradient 1 1 1  0 0 1\n");
    CHECK_EQ(grad.background.sample({0, 1, 0}), Color(0, 0, 1));
    CHECK_EQ(grad.background.sample({0, -1, 0}), Color(1, 1, 1));
}

TEST(scene_errors_report_line_numbers) {
    CHECK(throws_with("\n\nfrobnicate 1 2\n", "unknown command 'frobnicate'", 3));
    CHECK(throws_with("sphere 0 0 0 1 nomat\n", "unknown material 'nomat'", 1));
    CHECK(throws_with(std::string(kBase) + "sphere 0 0 0 -1 m\n", "radius must be positive", 2));
    CHECK(throws_with(std::string(kBase) + "sphere 0 0 x 1 m\n", "expected a number", 2));
    CHECK(throws_with(std::string(kBase) + "sphere 0 0 0\n", "expected", 2));
    CHECK(throws_with(std::string(kBase) + "sphere 0 0 0 1 m wobble\n", "unknown modifier 'wobble'", 2));
    CHECK(throws_with("samples 0\n", "samples must be positive", 1));
    CHECK(throws_with("samples 1.5\n", "integer", 1));
    CHECK(throws_with("image 10\n", "expected height", 1));
    CHECK(throws_with("material x velvet 1 1 1\n", "unknown material kind 'velvet'", 1));
    CHECK(throws_with("material x lambertian 1 1 1 9\n", "unexpected extra token '9'", 1));
    CHECK(throws_with("camera fov 0\n", "fov must be between", 1));
    CHECK(throws_with("camera zoom 3\n", "unknown camera option 'zoom'", 1));
    CHECK(throws_with("tonemap sepia\n", "unknown tone map", 1));
    CHECK(throws_with("background lava\n", "unknown background", 1));
    CHECK(throws_with(std::string(kBase) + "plane 0 0 0 0 0 0 m\n", "normal must not be zero", 2));
}

TEST(scene_load_reports_missing_file) {
    bool threw = false;
    try {
        load_scene("/no/such/prism/scene.scene");
    } catch (const std::runtime_error& e) {
        threw = std::string(e.what()).find("cannot open") != std::string::npos;
    }
    CHECK(threw);
}

TEST(bundled_scenes_all_parse) {
    const char* names[] = {"spheres", "cornell", "dof", "triangles", "lights", "gallery"};
    for (const char* n : names) {
        Scene s = load_scene(std::string(PRISM_SOURCE_DIR) + "/scenes/" + n + ".scene");
        CHECK(s.world.size() > 0);
        CHECK(s.width > 0);
    }
}

TEST(scene_disk_ring_cylinder_commands) {
    std::string text = std::string(kBase) +
        "disk 0 0 0  0 1 0  1  m\n"
        "ring 0 0 0  0 1 0  3 2  m\n"
        "cylinder 5 0 5  0.5 2 capped m\n"
        "cylinder 9 0 9  0.5 2 open m rotate_z 90\n";
    Scene s = parse_scene(text);
    CHECK_EQ(s.world.size(), size_t(4));
    HitRecord rec;
    CHECK(s.world.hit(Ray({0.5, 4, 0}, {0, -1, 0}), Interval(0.001, kInfinity), rec));
    CHECK(s.world.hit(Ray({5, 4, 5}, {0, -1, 0}), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.p.y, 2.0, 1e-9);
}

TEST(scene_new_shape_errors) {
    CHECK(throws_with(std::string(kBase) + "disk 0 0 0 0 0 0 1 m\n", "disk normal must not be zero", 2));
    CHECK(throws_with(std::string(kBase) + "disk 0 0 0 0 1 0 0 m\n", "radius must be positive", 2));
    CHECK(throws_with(std::string(kBase) + "ring 0 0 0 0 1 0 1 2 m\n", "0 <= inner < outer", 2));
    CHECK(throws_with(std::string(kBase) + "cylinder 0 0 0 1 2 hollow m\n", "expected 'capped' or 'open'", 2));
    CHECK(throws_with(std::string(kBase) + "cylinder 0 0 0 1 0 open m\n", "must be positive", 2));
}

TEST(background_defaults_to_sky_gradient) {
    Background bg;
    Color up = bg.sample({0, 1, 0});
    Color down = bg.sample({0, -1, 0});
    CHECK(up.z >= up.x);
    CHECK_EQ(down, Color(1, 1, 1));
    // direction length does not matter
    CHECK_EQ(bg.sample({0, 100, 0}), up);
}

TEST(scene_later_material_definition_replaces_earlier) {
    Scene s = parse_scene("material a emissive 1 1 1\nmaterial a emissive 2 2 2\n");
    HitRecord rec;
    CHECK_EQ(s.materials.size(), size_t(1));
    CHECK_EQ(s.materials["a"]->emitted(rec), Color(2, 2, 2));
}

TEST(scene_scale_and_rotate_x_modifiers) {
    Scene s = parse_scene(std::string(kBase) + "sphere 0 0 0 1 m scale 3 1 1\n");
    HitRecord rec;
    CHECK(s.world.hit(Ray({10, 0, 0}, {-1, 0, 0}), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.p.x, 3.0, 1e-9);  // stretched into an ellipsoid along x
    Scene r = parse_scene(std::string(kBase) + "cylinder 0 0 0 0.5 2 capped m rotate_x 90\n");
    CHECK(r.world.hit(Ray({0, 0, 10}, {0, 0, -1}), Interval(0.001, kInfinity), rec));
    CHECK(std::fabs(rec.p.y) < 0.51);  // the axis now lies along z, so the top view is a circle
}

TEST(scene_post_processing_hints) {
    Scene s = parse_scene("exposure -1.5\nbloom 0.4 2 0.05\ndenoise on\n");
    CHECK_NEAR(s.exposure, -1.5, 1e-12);
    CHECK(s.bloom);
    CHECK_NEAR(s.bloom_options.strength, 0.4, 1e-12);
    CHECK_NEAR(s.bloom_options.threshold, 2.0, 1e-12);
    CHECK_NEAR(s.bloom_options.radius, 0.05, 1e-12);
    CHECK(s.denoise);
    Scene t = parse_scene("bloom 0.2\ndenoise off\n");
    CHECK_NEAR(t.bloom_options.threshold, 1.0, 1e-12);  // defaults for the optional words
    CHECK(!t.denoise);
    CHECK(!parse_scene("bloom 0\n").bloom);
    CHECK(!Scene().bloom && !Scene().denoise && Scene().exposure == 0);
}

TEST(scene_post_processing_errors) {
    CHECK(throws_with("exposure 99\n", "within 20 stops", 1));
    CHECK(throws_with("bloom -1\n", "must not be negative", 1));
    CHECK(throws_with("bloom 0.3 -1\n", "threshold must not be negative", 1));
    CHECK(throws_with("bloom 0.3 1 0\n", "radius must be in", 1));
    CHECK(throws_with("denoise maybe\n", "'on' or 'off'", 1));
    CHECK(throws_with("exposure\n", "expected", 1));
}
