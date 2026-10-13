#include <filesystem>
#include <fstream>

#include "harness.h"
#include "scene.h"

using namespace prism;

namespace {

const char* kBase = "material m lambertian 0.5 0.5 0.5\n";

std::filesystem::path scratch_dir(const std::string& name) {
    auto dir = std::filesystem::temp_directory_path() / ("prism_scene_mesh_" + name);
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    return dir;
}

void write(const std::filesystem::path& p, const std::string& text) {
    std::ofstream(p) << text;
}

const char* kTriangleObj = "v 0 0 0\nv 2 0 0\nv 0 2 0\nf 1 2 3\n";

std::string scene_error(const std::string& text, const std::string& dir = "") {
    try {
        parse_scene(text, dir);
    } catch (const SceneError& e) {
        return e.what();
    }
    return "";
}

bool hits(const Scene& s, const Ray& r) {
    HitRecord rec;
    return s.hit(r, Interval(0.001, kInfinity), rec);
}

}  // namespace

TEST(scene_icosphere_places_a_scaled_mesh) {
    Scene s = parse_scene(std::string(kBase) + "icosphere 0 1 0  2  2 m\n");
    CHECK_EQ(s.world.size(), size_t(1));
    CHECK(hits(s, Ray(Point3(0, 1, -10), Vec3(0, 0, 1))));
    HitRecord rec;
    CHECK(s.hit(Ray(Point3(0, 1, -10), Vec3(0, 0, 1)), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.t, 8, 0.1);  // radius 2, so the near surface is about 8 away
    CHECK(!hits(s, Ray(Point3(0, 5, -10), Vec3(0, 0, 1))));
}

TEST(scene_torus_has_a_hole) {
    Scene s = parse_scene(std::string(kBase) + "torus 0 0 0  2 0.5 m\n");
    CHECK(!hits(s, Ray(Point3(0, 5, 0), Vec3(0, -1, 0))));     // straight through the hole
    CHECK(hits(s, Ray(Point3(2, 5, 0), Vec3(0, -1, 0))));      // through the tube
    CHECK(hits(s, Ray(Point3(-10, 0, 0), Vec3(1, 0, 0))));
}

TEST(scene_grid_supports_wave_and_flat_options) {
    Scene s = parse_scene(std::string(kBase) + "grid 0 0 0  10 20 m wave 0.5 1.5 flat\n");
    CHECK(hits(s, Ray(Point3(1, 5, 1), Vec3(0, -1, 0))));
    CHECK(!hits(s, Ray(Point3(8, 5, 0), Vec3(0, -1, 0))));
    Scene t = parse_scene(std::string(kBase) + "grid 0 0 0  10 4 m smooth rotate_x 90\n");
    CHECK(hits(t, Ray(Point3(0, 0, 5), Vec3(0, 0, -1))));
}

TEST(scene_modifiers_apply_after_mesh_options) {
    Scene s = parse_scene(std::string(kBase) + "icosphere 0 0 0 1 1 m flat translate 10 0 0\n");
    CHECK(hits(s, Ray(Point3(10, 0, -5), Vec3(0, 0, 1))));
    CHECK(!hits(s, Ray(Point3(0, 0, -5), Vec3(0, 0, 1))));
}

TEST(scene_identical_mesh_lines_share_one_mesh) {
    Scene s = parse_scene(std::string(kBase) +
                          "icosphere 0 0 0 1 3 m\nicosphere 4 0 0 1 3 m\nicosphere 8 0 0 2 3 m\nicosphere 0 5 0 1 2 m\n");
    CHECK_EQ(s.world.size(), size_t(4));
    CHECK_EQ(s.mesh_cache.size(), size_t(2));  // subdivision 3 shared three times, subdivision 2 once
}

TEST(scene_loads_obj_relative_to_the_scene_directory) {
    auto dir = scratch_dir("relative");
    write(dir / "tri.obj", kTriangleObj);
    Scene s = parse_scene(std::string(kBase) + "mesh tri.obj m\n", dir.string());
    CHECK(hits(s, Ray(Point3(0.5, 0.5, 5), Vec3(0, 0, -1))));
    CHECK(!hits(s, Ray(Point3(1.8, 1.8, 5), Vec3(0, 0, -1))));
    CHECK(s.warnings.empty());
}

TEST(scene_load_scene_uses_its_own_directory_for_obj_files) {
    auto dir = scratch_dir("loadscene");
    write(dir / "tri.obj", kTriangleObj);
    write(dir / "a.scene", std::string(kBase) + "mesh tri.obj m\n");
    Scene s = load_scene((dir / "a.scene").string());
    CHECK(hits(s, Ray(Point3(0.5, 0.5, 5), Vec3(0, 0, -1))));
}

TEST(scene_mesh_fit_centres_and_scales_the_model) {
    auto dir = scratch_dir("fit");
    write(dir / "tri.obj", kTriangleObj);
    Scene s = parse_scene(std::string(kBase) + "mesh tri.obj m fit 10 flat\n", dir.string());
    // The bounding box was 2x2, so it is now 10 wide and centred on the origin.
    CHECK(hits(s, Ray(Point3(-3, -3, 5), Vec3(0, 0, -1))));
    CHECK(!hits(s, Ray(Point3(4.9, 4.9, 5), Vec3(0, 0, -1))));
}

TEST(scene_mesh_group_selection_and_missing_group) {
    auto dir = scratch_dir("groups");
    write(dir / "g.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\nv 5 0 0\nv 6 0 0\nv 5 1 0\ng near\nf 1 2 3\ng far\nf 4 5 6\n");
    Scene s = parse_scene(std::string(kBase) + "mesh g.obj m group far\n", dir.string());
    CHECK(hits(s, Ray(Point3(5.2, 0.2, 5), Vec3(0, 0, -1))));
    CHECK(!hits(s, Ray(Point3(0.2, 0.2, 5), Vec3(0, 0, -1))));
    CHECK(scene_error(std::string(kBase) + "mesh g.obj m group nope\n", dir.string()).find("no group named 'nope'") != std::string::npos);
}

TEST(scene_obj_warnings_are_collected) {
    auto dir = scratch_dir("warn");
    write(dir / "w.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\nl 1 2\nf 1 2 3\n");
    Scene s = parse_scene(std::string(kBase) + "mesh w.obj m\n", dir.string());
    CHECK_EQ(s.warnings.size(), size_t(1));
    CHECK(s.warnings[0].find("w.obj") != std::string::npos);
}

TEST(scene_mesh_errors_have_useful_messages) {
    auto dir = scratch_dir("errors");
    write(dir / "bad.obj", "v 0 0 0\nv 1 0 0\nf 1 2 5\n");
    write(dir / "empty.obj", "v 0 0 0\n");
    std::string base(kBase);
    CHECK(scene_error(base + "mesh bad.obj m\n", dir.string()).find("line 2: in bad.obj: line 3: vertex index 5 is out of range") == 0);
    CHECK(scene_error(base + "mesh empty.obj m\n", dir.string()).find("contains no faces") != std::string::npos);
    CHECK(scene_error(base + "mesh missing.obj m\n", dir.string()).find("cannot open OBJ file") != std::string::npos);
    CHECK(scene_error(base + "mesh bad.obj nomat\n", dir.string()).find("unknown material 'nomat'") != std::string::npos);
    CHECK(scene_error(base + "icosphere 0 0 0 1 9 m\n").find("subdivisions must be between 0 and 7") != std::string::npos);
    CHECK(scene_error(base + "icosphere 0 0 0 -1 2 m\n").find("radius must be positive") != std::string::npos);
    CHECK(scene_error(base + "torus 0 0 0 0 1 m\n").find("torus radii must be positive") != std::string::npos);
    CHECK(scene_error(base + "grid 0 0 0 5 0 m\n").find("at least one cell") != std::string::npos);
    CHECK(scene_error(base + "grid 0 0 0 5 4 m wave 1\n").find("expected wave frequency") != std::string::npos);
    CHECK(scene_error(base + "mesh x.obj m fit -2\n").find("fit size must be positive") != std::string::npos);
    CHECK(scene_error(base + "icosphere 0 0 0 1 2 m group a\n").find("unknown modifier 'group'") != std::string::npos);
}
