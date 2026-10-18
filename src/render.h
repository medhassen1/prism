#pragma once
#include <cstdint>
#include <functional>

#include "aov.h"
#include "image.h"
#include "scene.h"

namespace prism {

struct RenderSettings {
    int width = 400;
    int height = 0;      // 0 derives the height from the camera aspect ratio
    int samples = 50;    // samples per pixel (an upper bound when a time limit is set)
    int max_depth = 20;  // maximum ray bounces
    uint64_t seed = 1;

    int threads = 1;       // worker threads; 0 picks the hardware concurrency
    int tile = 16;         // square tile edge in pixels
    int pass_samples = 0;  // samples per progressive pass; 0 means one pass (or 1 sample with a time limit)
    double time_limit = 0; // seconds; stop after the first pass that ends past this. 0 means none
    bool collect_aov = false;  // also record albedo, normal and depth for denoising
};

/// Radiance arriving along `r`: emission, explicit light sampling and scattered light, with
/// Russian roulette ending long paths. `aov`, when given, receives first-hit data.
Color ray_color(const Ray& r, const Scene& scene, int depth, Rng& rng, Aov* aov = nullptr);

struct RenderResult {
    Image image;         // average over the samples taken so far
    AovBuffers aov;      // filled when RenderSettings::collect_aov is set
    int samples = 0;     // samples per pixel actually taken
    int passes = 0;
    double seconds = 0;
    bool stopped_early = false;  // time limit or the callback ended the render before `samples`
};

/// Called after each pass with the running average. Return false to stop rendering.
using PassCallback = std::function<bool(const Image& current, int samples_done, int pass)>;
/// Called with (units_done, units_total) as tiles finish; may arrive from any worker thread but
/// calls are serialised.
using ProgressCallback = std::function<void(int, int)>;

/// Render in passes across worker threads. Each (pass, tile) has its own random stream, so the
/// image is identical for any thread count.
RenderResult render_passes(const Scene& scene, const RenderSettings& settings, const PassCallback& on_pass = nullptr,
                           const ProgressCallback& progress = nullptr);

/// Render the whole scene. `progress` is called with (tiles_done, total_tiles).
Image render(const Scene& scene, const RenderSettings& settings, const ProgressCallback& progress = nullptr);

/// Image height for `settings`, deriving it from the scene aspect ratio when unset.
int resolved_height(const Scene& scene, const RenderSettings& settings);

/// Combine CLI-style settings with the hints a scene file provides.
RenderSettings resolve_settings(const Scene& scene, const RenderSettings& requested,
                                bool width_given, bool samples_given, bool depth_given);

}  // namespace prism
