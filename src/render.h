#pragma once
#include <cstdint>
#include <functional>

#include "image.h"
#include "scene.h"

namespace prism {

struct RenderSettings {
    int width = 400;
    int height = 0;      // 0 derives the height from the camera aspect ratio
    int samples = 50;    // samples per pixel
    int max_depth = 20;  // maximum ray bounces
    uint64_t seed = 1;
};

/// Radiance arriving along `r`. Emission from hit surfaces plus scattered light.
Color ray_color(const Ray& r, const Scene& scene, int depth, Rng& rng);

/// Render the whole scene. `progress` is called with (rows_done, total_rows).
Image render(const Scene& scene, const RenderSettings& settings,
             const std::function<void(int, int)>& progress = nullptr);

/// Combine CLI-style settings with the hints a scene file provides.
RenderSettings resolve_settings(const Scene& scene, const RenderSettings& requested,
                                bool width_given, bool samples_given, bool depth_given);

}  // namespace prism
