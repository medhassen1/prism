#include <filesystem>
#include <fstream>

#include "harness.h"
#include "scene.h"

using namespace prism;

namespace {

bool fails_with(const std::string& text, const std::string& needle) {
    try {
        parse_scene(text);
    } catch (const SceneError& e) {
        return std::string(e.what()).find(needle) != std::string::npos;
    }
    return false;
}

HitRecord at(double u, double v, Point3 p) {
    HitRecord rec;
    rec.u = u;
    rec.v = v;
    rec.p = p;
    return rec;
}

}  // namespace

TEST(scene_defines_every_texture_kind) {
    Scene s = parse_scene(
        "texture a solid 1 0 0\n"
        "texture b checker 2 0 0 0 1 1 1\n"
        "texture c uvchecker 4 2 0 0 0 1 1 1\n"
        "texture d noise turbulence 3 0 0 0 1 1 1\n");
    CHECK_EQ(s.textures.size(), size_t(4));
    CHECK_EQ(s.textures["a"]->value(0, 0, {}), Color(1, 0, 0));
    CHECK_EQ(s.textures["c"]->value(0.1, 0.1, {}), Color(0, 0, 0));
    CHECK_EQ(s.textures["c"]->value(0.3, 0.1, {}), Color(1, 1, 1));
}

TEST(textured_materials_sample_the_texture_at_the_hit) {
    Scene s = parse_scene(
        "texture board uvchecker 2 2 0.1 0.1 0.1 0.9 0.9 0.9\n"
        "material m lambertian texture board\n"
        "material g emissive texture board\n");
    auto* lam = dynamic_cast<Lambertian*>(s.materials["m"].get());
    CHECK(lam != nullptr);
    CHECK_EQ(s.materials["m"]->diffuse_albedo(at(0.1, 0.1, {})), Color(0.1, 0.1, 0.1));
    CHECK_EQ(s.materials["m"]->diffuse_albedo(at(0.6, 0.1, {})), Color(0.9, 0.9, 0.9));
    CHECK_EQ(s.materials["g"]->emitted(at(0.6, 0.6, {})), Color(0.1, 0.1, 0.1));
}

TEST(textured_metal_keeps_its_fuzz) {
    Scene s = parse_scene("texture t solid 0.8 0.8 0.8\nmaterial m metal texture t 0.25\n");
    auto* metal = dynamic_cast<Metal*>(s.materials["m"].get());
    CHECK(metal != nullptr);
    CHECK_NEAR(metal->fuzz(), 0.25, 1e-12);
}

TEST(texture_errors_name_the_problem_and_line) {
    CHECK(fails_with("texture a wavy 1\n", "unknown texture kind 'wavy'"));
    CHECK(fails_with("texture a checker 0 1 1 1 0 0 0\n", "frequency must be positive"));
    CHECK(fails_with("texture a uvchecker 0 2 1 1 1 0 0 0\n", "positive columns and rows"));
    CHECK(fails_with("texture a noise gritty 1 1 1 1 0 0 0\n", "unknown noise style"));
    CHECK(fails_with("texture a noise smooth 0 1 1 1 0 0 0\n", "scale must be positive"));
    CHECK(fails_with("texture a image missing.ppm\n", "missing.ppm"));
    CHECK(fails_with("material m lambertian texture nope\n", "unknown texture 'nope'"));
    CHECK(fails_with("\n\ntexture a solid 1 1\n", "line 3"));
}

TEST(image_texture_loads_relative_to_the_scene_file) {
    auto dir = std::filesystem::temp_directory_path() / "prism_scene_tex_img";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    {
        std::ofstream f(dir / "px.ppm", std::ios::binary);
        f << "P6\n2 1\n255\n";
        const unsigned char px[6] = {255, 0, 0, 0, 0, 255};
        f.write(reinterpret_cast<const char*>(px), 6);
    }
    std::ofstream(dir / "t.scene") << "texture img image px.ppm clamp\nmaterial m lambertian texture img\n";
    Scene s = load_scene((dir / "t.scene").string());
    Color left = s.textures["img"]->value(0.1, 0.5, {});
    CHECK(left.x > 0.5 && left.z < 0.5);
    CHECK(fails_with("texture i image px.ppm sideways\n", "wrap mode"));
}
