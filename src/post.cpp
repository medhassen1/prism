#include "post.h"

#include <algorithm>
#include <cmath>

namespace prism {

std::vector<double> gaussian_kernel(double sigma) {
    if (sigma < 0.3) return {1.0};
    const int radius = std::max(1, static_cast<int>(std::ceil(3 * sigma)));
    std::vector<double> k(2 * radius + 1);
    double sum = 0;
    for (int i = -radius; i <= radius; ++i) {
        k[i + radius] = std::exp(-0.5 * i * i / (sigma * sigma));
        sum += k[i + radius];
    }
    for (double& v : k) v /= sum;
    return k;
}

void apply_exposure(Image& img, double stops) {
    const double scale = std::pow(2.0, stops);
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) img.at(x, y) = img.at(x, y) * scale;
}

namespace {

/// Blur along one axis with clamped edges; `horizontal` picks the axis.
Image blur_axis(const Image& src, const std::vector<double>& k, bool horizontal) {
    const int w = src.width(), h = src.height();
    const int r = static_cast<int>(k.size() / 2);
    Image out(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            Color acc{0, 0, 0};
            for (int i = -r; i <= r; ++i) {
                int sx = horizontal ? std::clamp(x + i, 0, w - 1) : x;
                int sy = horizontal ? y : std::clamp(y + i, 0, h - 1);
                acc += src.at(sx, sy) * k[i + r];
            }
            out.at(x, y) = acc;
        }
    }
    return out;
}

}  // namespace

void apply_bloom(Image& img, const BloomOptions& o) {
    if (img.width() == 0 || img.height() == 0 || o.strength <= 0) return;
    Image bright(img.width(), img.height());
    for (int y = 0; y < img.height(); ++y) {
        for (int x = 0; x < img.width(); ++x) {
            const Color& c = img.at(x, y);
            // Subtract the threshold per channel so the glow fades in smoothly.
            bright.at(x, y) = {std::max(0.0, c.x - o.threshold), std::max(0.0, c.y - o.threshold),
                               std::max(0.0, c.z - o.threshold)};
        }
    }
    const double sigma = std::max(0.5, o.radius * img.width());
    const std::vector<double> k = gaussian_kernel(sigma);
    // Two blurs of different width give a glow with both a tight core and a wide halo.
    Image tight = blur_axis(blur_axis(bright, k, true), k, false);
    const std::vector<double> wide_k = gaussian_kernel(sigma * 3);
    Image wide = blur_axis(blur_axis(bright, wide_k, true), wide_k, false);
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) img.at(x, y) += (tight.at(x, y) * 0.6 + wide.at(x, y) * 0.4) * o.strength;
}

}  // namespace prism
