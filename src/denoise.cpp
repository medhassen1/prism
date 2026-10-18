#include "denoise.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace prism {

namespace {

// B3-spline kernel taps: 1/16, 1/4, 3/8, 1/4, 1/16.
constexpr double kTaps[5] = {1.0 / 16, 1.0 / 4, 3.0 / 8, 1.0 / 4, 1.0 / 16};
constexpr double kMinAlbedo = 0.02;

/// Bounded stand-in for colour used only to judge similarity, so one bright firefly cannot
/// dominate the weights.
Color compress(const Color& c) {
    return {c.x / (1 + c.x), c.y / (1 + c.y), c.z / (1 + c.z)};
}

Color divide(const Color& a, const Color& b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }

double dist2(const Color& a, const Color& b) {
    Color d = a - b;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

}  // namespace

Image denoise(const Image& color, const AovBuffers& aov, const DenoiseOptions& options) {
    const int w = color.width(), h = color.height();
    if (aov.width != w || aov.height != h || aov.empty()) {
        throw std::invalid_argument("denoise needs auxiliary buffers matching the image size");
    }
    const size_t n = static_cast<size_t>(w) * h;

    // Work in demodulated light so texture and albedo edges are never blurred.
    std::vector<Color> cur(n), next(n), safe_albedo(n);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            size_t i = static_cast<size_t>(y) * w + x;
            Color a = aov.albedo[i];
            safe_albedo[i] = {std::max(a.x, kMinAlbedo), std::max(a.y, kMinAlbedo), std::max(a.z, kMinAlbedo)};
            cur[i] = options.demodulate ? divide(color.at(x, y), safe_albedo[i]) : color.at(x, y);
        }
    }
    for (int iter = 0; iter < std::max(0, options.iterations); ++iter) {
        const int step = 1 << iter;
        const double sigma_c2 = std::pow(options.sigma_color / std::pow(std::max(1.0, options.color_decay), iter), 2.0) + 1e-6;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const size_t p = static_cast<size_t>(y) * w + x;
                const Color cp = compress(cur[p]);
                const Vec3& np = aov.normal[p];
                const double zp = aov.depth[p];
                Color sum{0, 0, 0};
                double wsum = 0;
                for (int dy = -2; dy <= 2; ++dy) {
                    const int qy = y + dy * step;
                    if (qy < 0 || qy >= h) continue;
                    for (int dx = -2; dx <= 2; ++dx) {
                        const int qx = x + dx * step;
                        if (qx < 0 || qx >= w) continue;
                        const size_t q = static_cast<size_t>(qy) * w + qx;
                        double weight = kTaps[dx + 2] * kTaps[dy + 2];
                        if (q != p) {
                            weight *= std::exp(-dist2(cp, compress(cur[q])) / sigma_c2);
                            double nd = std::max(0.0, dot(np, aov.normal[q]));
                            weight *= std::pow(nd, options.sigma_normal);
                            double zd = std::fabs(zp - aov.depth[q]) / (options.sigma_depth * (0.05 + std::min(zp, 1e3)));
                            weight *= std::exp(-zd);
                        }
                        sum += cur[q] * weight;
                        wsum += weight;
                    }
                }
                next[p] = wsum > 0 ? sum / wsum : cur[p];
            }
        }
        cur.swap(next);
    }

    Image out(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            size_t i = static_cast<size_t>(y) * w + x;
            out.at(x, y) = options.demodulate ? cur[i] * safe_albedo[i] : cur[i];
        }
    }
    return out;
}

}  // namespace prism
