#include "scene.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <vector>

#include "box.h"
#include "cylinder.h"
#include "disk.h"
#include "instance.h"
#include "light.h"
#include "mesh.h"
#include "mesh_gen.h"
#include "obj.h"
#include "plane.h"
#include "sphere.h"
#include "triangle.h"

namespace prism {

namespace {

struct Tokens {
    std::vector<std::string> words;
    size_t pos = 0;
    int line;

    bool done() const { return pos >= words.size(); }
    const std::string& peek() const { return words[pos]; }

    /// Look at the next word without consuming it (throws if there is none).
    const std::string& peek_word(const char* what) const {
        if (done()) throw SceneError(line, std::string("expected ") + what);
        return words[pos];
    }
    std::string word(const char* what) {
        if (done()) throw SceneError(line, std::string("expected ") + what);
        return words[pos++];
    }
    double number(const char* what) {
        std::string w = word(what);
        char* end = nullptr;
        double v = std::strtod(w.c_str(), &end);
        if (end == w.c_str() || *end != '\0') {
            throw SceneError(line, std::string("expected a number for ") + what + ", got '" + w + "'");
        }
        return v;
    }
    int integer(const char* what) {
        double v = number(what);
        if (v != static_cast<int>(v)) throw SceneError(line, std::string(what) + " must be an integer");
        return static_cast<int>(v);
    }
    Vec3 vec(const char* what) {
        double x = number(what), y = number(what), z = number(what);
        return {x, y, z};
    }
    void expect_end() {
        if (!done()) throw SceneError(line, "unexpected extra token '" + peek() + "'");
    }
};

std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream in(s);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}

std::shared_ptr<Material> find_material(Scene& scene, Tokens& t) {
    std::string name = t.word("material name");
    auto it = scene.materials.find(name);
    if (it == scene.materials.end()) throw SceneError(t.line, "unknown material '" + name + "'");
    return it->second;
}

/// Trailing `rotate_x|rotate_y|rotate_z DEG`, `scale X Y Z`, `translate X Y Z` modifiers.
std::shared_ptr<Hittable> apply_modifiers(std::shared_ptr<Hittable> obj, Tokens& t) {
    Mat4 m = Mat4::identity();
    bool any = false;
    while (!t.done()) {
        std::string kw = t.word("modifier");
        any = true;
        if (kw == "rotate_x") m = Mat4::rotate_x(degrees_to_radians(t.number("angle"))) * m;
        else if (kw == "rotate_y") m = Mat4::rotate_y(degrees_to_radians(t.number("angle"))) * m;
        else if (kw == "rotate_z") m = Mat4::rotate_z(degrees_to_radians(t.number("angle"))) * m;
        else if (kw == "scale") m = Mat4::scale(t.vec("scale")) * m;
        else if (kw == "translate") m = Mat4::translate(t.vec("translate")) * m;
        else throw SceneError(t.line, "unknown modifier '" + kw + "'");
    }
    return any ? std::make_shared<Instance>(std::move(obj), m) : obj;
}

struct MeshOptions {
    bool smooth = true;
    std::string group;
    double fit = 0;
    bool has_wave = false;
    double wave_amplitude = 0, wave_frequency = 1;
};

/// Optional words that may follow a mesh's material: flat|smooth, group NAME, fit SIZE, wave AMP FREQ.
MeshOptions parse_mesh_options(Tokens& t, bool allow_obj, bool allow_wave) {
    MeshOptions o;
    while (!t.done()) {
        const std::string& w = t.peek();
        if (w == "flat") {
            t.word("option");
            o.smooth = false;
        } else if (w == "smooth") {
            t.word("option");
            o.smooth = true;
        } else if (allow_obj && w == "group") {
            t.word("option");
            o.group = t.word("group name");
        } else if (allow_obj && w == "fit") {
            t.word("option");
            o.fit = t.number("fit size");
            if (o.fit <= 0) throw SceneError(t.line, "fit size must be positive");
        } else if (allow_wave && w == "wave") {
            t.word("option");
            o.has_wave = true;
            o.wave_amplitude = t.number("wave amplitude");
            o.wave_frequency = t.number("wave frequency");
        } else {
            break;  // a transform modifier, handled by the caller
        }
    }
    return o;
}

std::string mesh_key(const std::string& kind, const std::string& params, const std::string& material, bool smooth) {
    return kind + "|" + params + "|" + material + "|" + (smooth ? "smooth" : "flat");
}

/// Wrap `data` in a Mesh (reusing an identical one from the cache) and place it with `to_world`.
std::shared_ptr<Hittable> place_mesh(Scene& scene, const std::string& key, const MeshData& data,
                                     const std::shared_ptr<Material>& mat, bool smooth, const Mat4& to_world,
                                     int line) {
    auto it = scene.mesh_cache.find(key);
    if (it == scene.mesh_cache.end()) {
        try {
            it = scene.mesh_cache.emplace(key, std::make_shared<Mesh>(std::make_shared<MeshData>(data), mat, smooth)).first;
        } catch (const std::invalid_argument& e) {
            throw SceneError(line, e.what());
        }
    }
    return std::make_shared<Instance>(it->second, to_world);
}

std::shared_ptr<Texture> find_texture(Scene& scene, Tokens& t) {
    std::string name = t.word("texture name");
    auto it = scene.textures.find(name);
    if (it == scene.textures.end()) throw SceneError(t.line, "unknown texture '" + name + "'");
    return it->second;
}

/// `texture NAME solid|checker|uvchecker|noise|image ...` registers a named texture.
void parse_texture(Scene& scene, Tokens& t) {
    std::string name = t.word("texture name");
    std::string kind = t.word("texture kind");
    std::shared_ptr<Texture> tex;
    if (kind == "solid") {
        tex = std::make_shared<SolidColor>(t.vec("colour"));
    } else if (kind == "checker") {
        double freq = t.number("frequency");
        if (freq <= 0) throw SceneError(t.line, "checker frequency must be positive");
        Color a = t.vec("even colour");
        Color b = t.vec("odd colour");
        tex = std::make_shared<CheckerTexture>(freq, a, b);
    } else if (kind == "uvchecker") {
        int cols = t.integer("columns"), rows = t.integer("rows");
        if (cols <= 0 || rows <= 0) throw SceneError(t.line, "uvchecker needs positive columns and rows");
        Color a = t.vec("even colour");
        Color b = t.vec("odd colour");
        tex = std::make_shared<UvCheckerTexture>(cols, rows, a, b);
    } else if (kind == "noise") {
        std::string style = t.word("noise style");
        NoiseStyle ns;
        if (style == "smooth") ns = NoiseStyle::kSmooth;
        else if (style == "turbulence") ns = NoiseStyle::kTurbulence;
        else if (style == "marble") ns = NoiseStyle::kMarble;
        else throw SceneError(t.line, "unknown noise style '" + style + "'");
        double scale = t.number("scale");
        if (scale <= 0) throw SceneError(t.line, "noise scale must be positive");
        Color lo = t.vec("low colour");
        Color hi = t.vec("high colour");
        tex = std::make_shared<NoiseTexture>(ns, scale, lo, hi);
    } else if (kind == "image") {
        std::string path = t.word("image path");
        WrapMode wrap = WrapMode::kRepeat;
        if (!t.done()) {
            std::string w = t.word("wrap mode");
            if (w == "clamp") wrap = WrapMode::kClamp;
            else if (w != "repeat") throw SceneError(t.line, "wrap mode must be 'repeat' or 'clamp'");
        }
        std::string full = std::filesystem::path(path).is_absolute() || scene.base_dir.empty()
                               ? path
                               : (std::filesystem::path(scene.base_dir) / path).string();
        try {
            tex = ImageTexture::from_ppm_file(full, wrap);
        } catch (const std::runtime_error& e) {
            throw SceneError(t.line, e.what());
        }
    } else {
        throw SceneError(t.line, "unknown texture kind '" + kind + "'");
    }
    t.expect_end();
    scene.textures[name] = std::move(tex);
}

void parse_material(Scene& scene, Tokens& t) {
    std::string name = t.word("material name");
    std::string kind = t.word("material kind");
    std::shared_ptr<Material> mat;
    const bool textured = !t.done() && t.peek() == "texture" && (kind == "lambertian" || kind == "metal" || kind == "emissive");
    if (textured) t.word("texture keyword");
    if (kind == "lambertian") {
        mat = textured ? std::make_shared<Lambertian>(find_texture(scene, t)) : std::make_shared<Lambertian>(t.vec("albedo"));
    } else if (kind == "metal") {
        if (textured) {
            auto tex = find_texture(scene, t);
            mat = std::make_shared<Metal>(tex, t.number("fuzz"));
        } else {
            Color c = t.vec("albedo");
            mat = std::make_shared<Metal>(c, t.number("fuzz"));
        }
    } else if (kind == "dielectric") {
        double ior = t.number("refraction index");
        if (ior <= 0) throw SceneError(t.line, "refraction index must be positive");
        mat = std::make_shared<Dielectric>(ior);
    } else if (kind == "emissive") {
        mat = textured ? std::make_shared<Emissive>(find_texture(scene, t)) : std::make_shared<Emissive>(t.vec("radiance"));
    } else {
        throw SceneError(t.line, "unknown material kind '" + kind + "'");
    }
    t.expect_end();
    scene.materials[name] = std::move(mat);
}

/// `light point POS INTENSITY`, `light spot POS TARGET INTENSITY INNER OUTER`,
/// `light area CORNER EDGE_U EDGE_V RADIANCE` (also adds the visible emitting quad).
void parse_light(Scene& scene, Tokens& t) {
    std::string kind = t.word("light kind");
    if (kind == "point") {
        Point3 pos = t.vec("position");
        Color intensity = t.vec("intensity");
        t.expect_end();
        scene.lights.push_back(std::make_shared<PointLight>(pos, intensity));
    } else if (kind == "spot") {
        Point3 pos = t.vec("position");
        Point3 target = t.vec("target");
        Color intensity = t.vec("intensity");
        double inner = t.number("inner angle"), outer = t.number("outer angle");
        t.expect_end();
        try {
            scene.lights.push_back(std::make_shared<SpotLight>(pos, target, intensity, inner, outer));
        } catch (const std::invalid_argument& e) {
            throw SceneError(t.line, e.what());
        }
    } else if (kind == "area") {
        Point3 q = t.vec("corner");
        Vec3 u = t.vec("edge u"), v = t.vec("edge v");
        Color radiance = t.vec("radiance");
        t.expect_end();
        try {
            scene.lights.push_back(std::make_shared<QuadLight>(q, u, v, radiance));
        } catch (const std::invalid_argument& e) {
            throw SceneError(t.line, e.what());
        }
        auto mat = std::make_shared<Emissive>(radiance, true);
        auto pair = std::make_shared<HittableList>();
        pair->add(std::make_shared<Triangle>(q, q + u, q + u + v, mat));
        pair->add(std::make_shared<Triangle>(q, q + u + v, q + v, mat));
        scene.world.add(pair);
        scene.light_materials.push_back(mat);
    } else {
        throw SceneError(t.line, "unknown light kind '" + kind + "'");
    }
}

void parse_camera(Scene& scene, Tokens& t) {
    // Keyword/value pairs in any order: from, at, up, fov, aperture, focus.
    while (!t.done()) {
        std::string key = t.word("camera option");
        CameraSettings& c = scene.camera;
        if (key == "from") c.look_from = t.vec("from");
        else if (key == "at") c.look_at = t.vec("at");
        else if (key == "up") c.up = t.vec("up");
        else if (key == "fov") c.vfov_degrees = t.number("fov");
        else if (key == "aperture") c.aperture = t.number("aperture");
        else if (key == "focus") c.focus_distance = t.number("focus");
        else throw SceneError(t.line, "unknown camera option '" + key + "'");
    }
    if (scene.camera.vfov_degrees <= 0 || scene.camera.vfov_degrees >= 180) {
        throw SceneError(t.line, "fov must be between 0 and 180 degrees");
    }
}

void parse_line(Scene& scene, Tokens& t) {
    std::string cmd = t.word("command");
    if (cmd == "image") {
        scene.width = t.integer("width");
        scene.height = t.integer("height");
        if (scene.width <= 0 || scene.height <= 0) throw SceneError(t.line, "image size must be positive");
        t.expect_end();
    } else if (cmd == "samples") {
        scene.samples = t.integer("samples");
        if (scene.samples <= 0) throw SceneError(t.line, "samples must be positive");
        t.expect_end();
    } else if (cmd == "depth") {
        scene.max_depth = t.integer("depth");
        if (scene.max_depth <= 0) throw SceneError(t.line, "depth must be positive");
        t.expect_end();
    } else if (cmd == "tonemap") {
        std::string mode = t.word("tone map mode");
        if (mode == "none") scene.tone_map = ToneMap::kNone;
        else if (mode == "reinhard") scene.tone_map = ToneMap::kReinhard;
        else if (mode == "aces") scene.tone_map = ToneMap::kAces;
        else if (mode == "filmic") scene.tone_map = ToneMap::kFilmic;
        else throw SceneError(t.line, "unknown tone map '" + mode + "'");
        t.expect_end();
    } else if (cmd == "exposure") {
        scene.exposure = t.number("stops");
        if (std::fabs(scene.exposure) > 20) throw SceneError(t.line, "exposure must be within 20 stops of zero");
        t.expect_end();
    } else if (cmd == "bloom") {
        double strength = t.number("strength");
        if (strength < 0) throw SceneError(t.line, "bloom strength must not be negative");
        BloomOptions b;
        b.strength = strength;
        if (!t.done()) b.threshold = t.number("threshold");
        if (!t.done()) b.radius = t.number("radius");
        if (b.threshold < 0) throw SceneError(t.line, "bloom threshold must not be negative");
        if (b.radius <= 0 || b.radius > 0.5) throw SceneError(t.line, "bloom radius must be in (0, 0.5]");
        t.expect_end();
        scene.bloom = strength > 0;
        scene.bloom_options = b;
    } else if (cmd == "denoise") {
        std::string mode = t.word("on|off");
        if (mode == "on") scene.denoise = true;
        else if (mode == "off") scene.denoise = false;
        else throw SceneError(t.line, "denoise must be 'on' or 'off'");
        t.expect_end();
    } else if (cmd == "background") {
        std::string kind = t.word("background kind");
        if (kind == "sky") {
            scene.background = Background{};
        } else if (kind == "color") {
            scene.background.sky = false;
            scene.background.top = t.vec("color");
        } else if (kind == "gradient") {
            scene.background.sky = true;
            scene.background.bottom = t.vec("bottom colour");
            scene.background.top = t.vec("top colour");
        } else {
            throw SceneError(t.line, "unknown background '" + kind + "'");
        }
        t.expect_end();
    } else if (cmd == "camera") {
        parse_camera(scene, t);
    } else if (cmd == "light") {
        parse_light(scene, t);
    } else if (cmd == "texture") {
        parse_texture(scene, t);
    } else if (cmd == "material") {
        parse_material(scene, t);
    } else if (cmd == "sphere") {
        Point3 c = t.vec("center");
        double r = t.number("radius");
        if (r <= 0) throw SceneError(t.line, "radius must be positive");
        auto mat = find_material(scene, t);
        scene.world.add(apply_modifiers(std::make_shared<Sphere>(c, r, mat), t));
    } else if (cmd == "plane") {
        Point3 p = t.vec("point");
        Vec3 n = t.vec("normal");
        if (n.near_zero()) throw SceneError(t.line, "plane normal must not be zero");
        auto mat = find_material(scene, t);
        scene.world.add(apply_modifiers(std::make_shared<Plane>(p, n, mat), t));
    } else if (cmd == "triangle") {
        Point3 a = t.vec("a"), b = t.vec("b"), c = t.vec("c");
        auto mat = find_material(scene, t);
        scene.world.add(apply_modifiers(std::make_shared<Triangle>(a, b, c, mat), t));
    } else if (cmd == "box") {
        Point3 lo = t.vec("min"), hi = t.vec("max");
        auto mat = find_material(scene, t);
        scene.world.add(apply_modifiers(std::make_shared<Box>(lo, hi, mat), t));
    } else if (cmd == "disk") {
        Point3 c = t.vec("center");
        Vec3 n = t.vec("normal");
        double r = t.number("radius");
        if (n.near_zero()) throw SceneError(t.line, "disk normal must not be zero");
        if (r <= 0) throw SceneError(t.line, "radius must be positive");
        auto mat = find_material(scene, t);
        scene.world.add(apply_modifiers(std::make_shared<Disk>(c, n, r, mat), t));
    } else if (cmd == "ring") {
        Point3 c = t.vec("center");
        Vec3 n = t.vec("normal");
        double outer = t.number("outer radius"), inner = t.number("inner radius");
        if (n.near_zero()) throw SceneError(t.line, "ring normal must not be zero");
        if (inner < 0 || outer <= inner) throw SceneError(t.line, "ring needs 0 <= inner < outer");
        auto mat = find_material(scene, t);
        scene.world.add(apply_modifiers(std::make_shared<Disk>(c, n, outer, mat, inner), t));
    } else if (cmd == "cylinder") {
        Point3 base = t.vec("base");
        double r = t.number("radius"), h = t.number("height");
        if (r <= 0 || h <= 0) throw SceneError(t.line, "cylinder radius and height must be positive");
        std::string cap = t.word("capped|open");
        if (cap != "capped" && cap != "open") throw SceneError(t.line, "expected 'capped' or 'open', got '" + cap + "'");
        auto mat = find_material(scene, t);
        scene.world.add(apply_modifiers(std::make_shared<Cylinder>(base, r, h, cap == "capped", mat), t));
    } else if (cmd == "quad") {
        // A parallelogram from a corner and two edge vectors, built from two triangles.
        Point3 q = t.vec("corner");
        Vec3 u = t.vec("edge u"), v = t.vec("edge v");
        auto mat = find_material(scene, t);
        auto pair = std::make_shared<HittableList>();
        pair->add(std::make_shared<Triangle>(q, q + u, q + u + v, mat));
        pair->add(std::make_shared<Triangle>(q, q + u + v, q + v, mat));
        scene.world.add(apply_modifiers(pair, t));
    } else if (cmd == "mesh") {
        std::string path = t.word("OBJ path");
        std::string mat_name = t.peek_word("material name");
        auto mat = find_material(scene, t);
        MeshOptions opt = parse_mesh_options(t, true, false);
        std::string full = std::filesystem::path(path).is_absolute() || scene.base_dir.empty()
                               ? path
                               : (std::filesystem::path(scene.base_dir) / path).string();
        std::string key = mesh_key("obj", full + "|" + opt.group + "|" + std::to_string(opt.fit), mat_name, opt.smooth);
        if (!scene.mesh_cache.count(key)) {
            try {
                ObjModel model = load_obj(full);
                for (const auto& w : model.warnings) scene.warnings.push_back(path + ": " + w);
                MeshData data = obj_to_mesh(model, opt.group);
                if (data.triangle_count() == 0) throw SceneError(t.line, "OBJ '" + path + "' contains no faces");
                if (!data.has_normals() && opt.smooth) data.compute_vertex_normals();
                if (opt.fit > 0) data.fit_to(opt.fit);
                scene.mesh_cache.emplace(key, std::make_shared<Mesh>(std::make_shared<MeshData>(std::move(data)), mat, opt.smooth));
            } catch (const ObjError& e) {
                throw SceneError(t.line, "in " + path + ": " + e.what());
            } catch (const std::invalid_argument& e) {
                throw SceneError(t.line, e.what());
            } catch (const std::runtime_error& e) {
                if (dynamic_cast<const SceneError*>(&e)) throw;
                throw SceneError(t.line, e.what());
            }
        }
        scene.world.add(apply_modifiers(scene.mesh_cache[key], t));
    } else if (cmd == "icosphere") {
        Point3 c = t.vec("center");
        double r = t.number("radius");
        int sub = t.integer("subdivisions");
        if (r <= 0) throw SceneError(t.line, "radius must be positive");
        std::string mat_name = t.peek_word("material name");
        auto mat = find_material(scene, t);
        MeshOptions opt = parse_mesh_options(t, false, false);
        MeshData data;
        try {
            data = make_icosphere(sub);
        } catch (const std::invalid_argument& e) {
            throw SceneError(t.line, e.what());
        }
        Mat4 place = Mat4::translate(c) * Mat4::scale(Vec3(r, r, r));
        scene.world.add(apply_modifiers(
            place_mesh(scene, mesh_key("icosphere", std::to_string(sub), mat_name, opt.smooth), data, mat, opt.smooth, place, t.line), t));
    } else if (cmd == "torus") {
        Point3 c = t.vec("center");
        double major = t.number("major radius"), minor = t.number("minor radius");
        std::string mat_name = t.peek_word("material name");
        auto mat = find_material(scene, t);
        MeshOptions opt = parse_mesh_options(t, false, false);
        MeshData data;
        try {
            data = make_torus(major, minor, 64, 32);
        } catch (const std::invalid_argument& e) {
            throw SceneError(t.line, e.what());
        }
        scene.world.add(apply_modifiers(
            place_mesh(scene, mesh_key("torus", std::to_string(major) + "," + std::to_string(minor), mat_name, opt.smooth), data, mat,
                       opt.smooth, Mat4::translate(c), t.line),
            t));
    } else if (cmd == "grid") {
        Point3 c = t.vec("center");
        double size = t.number("size");
        int cells = t.integer("cells");
        std::string mat_name = t.peek_word("material name");
        auto mat = find_material(scene, t);
        MeshOptions opt = parse_mesh_options(t, false, true);
        MeshData data;
        try {
            data = make_grid(cells, size, opt.has_wave ? opt.wave_amplitude : 0, opt.wave_frequency);
        } catch (const std::invalid_argument& e) {
            throw SceneError(t.line, e.what());
        }
        std::string params = std::to_string(size) + "," + std::to_string(cells) + "," + std::to_string(opt.wave_amplitude) + "," +
                             std::to_string(opt.wave_frequency);
        scene.world.add(apply_modifiers(
            place_mesh(scene, mesh_key("grid", params, mat_name, opt.smooth), data, mat, opt.smooth, Mat4::translate(c), t.line), t));
    } else {
        throw SceneError(t.line, "unknown command '" + cmd + "'");
    }
}

}  // namespace

size_t Scene::mesh_triangle_count() const {
    size_t n = 0;
    for (const auto& entry : mesh_cache) n += static_cast<const Mesh*>(entry.second.get())->data().triangle_count();
    return n;
}

void Scene::drop_accel() {
    accel.reset();
    bvh_stats = {};
    unbounded_objects = 0;
    for (auto& entry : mesh_cache) static_cast<Mesh*>(entry.second.get())->set_use_bvh(false);
}

void Scene::build_accel() {
    for (auto& entry : mesh_cache) static_cast<Mesh*>(entry.second.get())->set_use_bvh(true);
    std::vector<std::shared_ptr<Hittable>> bounded, unbounded;
    for (const auto& o : world.objects()) {
        AABB box;
        (o->bounding_box(box) ? bounded : unbounded).push_back(o);
    }
    if (bounded.size() < 2) {
        drop_accel();
        return;
    }
    auto bvh = std::make_shared<BVH>(std::move(bounded));
    bvh_stats = bvh->stats();
    unbounded_objects = unbounded.size();
    auto combined = std::make_shared<HittableList>();
    combined->add(bvh);
    for (auto& u : unbounded) combined->add(std::move(u));
    accel = std::move(combined);
}

Scene parse_scene(const std::string& text, const std::string& base_dir) {
    Scene scene;
    scene.base_dir = base_dir;
    std::istringstream in(text);
    std::string raw;
    int line_no = 0;
    while (std::getline(in, raw)) {
        ++line_no;
        auto hash = raw.find('#');
        if (hash != std::string::npos) raw.erase(hash);
        Tokens t{split(raw), 0, line_no};
        if (t.words.empty()) continue;
        parse_line(scene, t);
    }
    scene.build_accel();
    return scene;
}

Scene load_scene(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open scene file '" + path + "'");
    std::stringstream ss;
    ss << f.rdbuf();
    return parse_scene(ss.str(), std::filesystem::path(path).parent_path().string());
}

}  // namespace prism
