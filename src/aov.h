#pragma once
#include <vector>

#include "color.h"
#include "vec3.h"

namespace prism {

/// First-hit data for one camera ray, used to guide the denoiser.
struct Aov {
    Color albedo{0, 0, 0};  // surface colour at the first hit (background colour on a miss)
    Vec3 normal{0, 0, 0};   // shading normal facing the camera; zero on a miss
    double depth = 0;       // distance along the ray; kMissDepth on a miss
};

/// Depth reported for rays that leave the scene. Large but finite so averages stay finite.
constexpr double kMissDepth = 1e4;

/// Per-pixel auxiliary buffers ("arbitrary output variables"), averaged over all samples.
struct AovBuffers {
    int width = 0, height = 0;
    std::vector<Color> albedo;
    std::vector<Vec3> normal;
    std::vector<double> depth;

    AovBuffers() = default;
    AovBuffers(int w, int h)
        : width(w), height(h), albedo(static_cast<size_t>(w) * h), normal(static_cast<size_t>(w) * h),
          depth(static_cast<size_t>(w) * h) {}

    bool empty() const { return albedo.empty(); }
    size_t index(int x, int y) const { return static_cast<size_t>(y) * width + x; }
};

}  // namespace prism
