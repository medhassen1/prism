#pragma once
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "bvh.h"
#include "camera.h"
#include "color.h"
#include "hittable_list.h"
#include "light.h"
#include "post.h"
#include "material.h"

namespace prism {

/// Raised for any problem in a scene file; carries the 1-based line number.
class SceneError : public std::runtime_error {
public:
    SceneError(int line, const std::string& message)
        : std::runtime_error("line " + std::to_string(line) + ": " + message), line_(line) {}
    int line() const { return line_; }

private:
    int line_;
};

struct Background {
    bool sky = true;  // vertical gradient when true, otherwise flat `top`
    Color top{0.5, 0.7, 1.0};
    Color bottom{1.0, 1.0, 1.0};

    Color sample(const Vec3& direction) const {
        if (!sky) return top;
        double t = 0.5 * (unit(direction).y + 1.0);
        return lerp(bottom, top, t);
    }
};

struct Scene {
    HittableList world;
    CameraSettings camera;
    Background background;
    ToneMap tone_map = ToneMap::kNone;
    // Post-processing hints from the file.
    double exposure = 0;       // stops, applied before tone mapping
    bool bloom = false;
    BloomOptions bloom_options;
    bool denoise = false;
    // Optional render hints from the file; zero means "not specified".
    int width = 0, height = 0, samples = 0, max_depth = 0;
    std::map<std::string, std::shared_ptr<Material>> materials;
    std::map<std::string, std::shared_ptr<Texture>> textures;
    /// Lights sampled explicitly by the path tracer.
    std::vector<std::shared_ptr<Light>> lights;
    /// Materials of the visible quads that back area lights (kept alive with the scene).
    std::vector<std::shared_ptr<Material>> light_materials;

    /// Directory that relative file references (OBJ paths) are resolved against.
    std::string base_dir;
    /// Meshes already built, keyed by their parameters, so repeated lines share one BVH.
    std::map<std::string, std::shared_ptr<Hittable>> mesh_cache;
    /// Non-fatal notes gathered while loading (for example unsupported OBJ directives).
    std::vector<std::string> warnings;

    /// Acceleration structure over `world`; null until build_accel() runs.
    std::shared_ptr<Hittable> accel;
    BVH::Stats bvh_stats;
    size_t unbounded_objects = 0;

    /// Find the closest hit in the scene, using the BVH when one was built.
    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const {
        const Hittable& target = accel ? static_cast<const Hittable&>(*accel) : world;
        return target.hit(r, t_range, rec);
    }

    /// True if anything blocks the straight path from `from` along unit `dir` before `distance`.
    bool occluded(const Point3& from, const Vec3& dir, double distance) const {
        HitRecord rec;
        return hit(Ray(from, dir), Interval(0.001, distance - 0.001), rec);
    }

    /// Triangles across the distinct meshes (shared meshes are counted once).
    size_t mesh_triangle_count() const;

    /// Put all bounded objects into a BVH; unbounded ones (planes) stay in a side list.
    void build_accel();
    /// Forget the BVH and turn off the ones inside meshes, so rays test every object and
    /// every triangle (for comparison and debugging). build_accel() turns them back on.
    void drop_accel();
};

Scene parse_scene(const std::string& text, const std::string& base_dir = "");
Scene load_scene(const std::string& path);

}  // namespace prism
