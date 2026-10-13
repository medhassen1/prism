#pragma once
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

#include "camera.h"
#include "color.h"
#include "hittable_list.h"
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
    // Optional render hints from the file; zero means "not specified".
    int width = 0, height = 0, samples = 0, max_depth = 0;
    std::map<std::string, std::shared_ptr<Material>> materials;
};

Scene parse_scene(const std::string& text);
Scene load_scene(const std::string& path);

}  // namespace prism
