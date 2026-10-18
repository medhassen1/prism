#include "metrics.h"

#include <cmath>
#include <stdexcept>

namespace prism {

namespace {

void require_same_size(const Image& a, const Image& b) {
    if (a.width() != b.width() || a.height() != b.height()) {
        throw std::invalid_argument("images must have the same dimensions");
    }
}

double encode(double linear) {
    double g = linear_to_gamma(linear);
    return g < 0 ? 0 : (g > 1 ? 1 : g);
}

}  // namespace

double mse(const Image& a, const Image& b, ToneMap mode) {
    require_same_size(a, b);
    if (a.width() == 0 || a.height() == 0) return 0;
    double sum = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x) {
            Color ca = tone_map(a.at(x, y), mode), cb = tone_map(b.at(x, y), mode);
            double dx = encode(ca.x) - encode(cb.x), dy = encode(ca.y) - encode(cb.y), dz = encode(ca.z) - encode(cb.z);
            sum += dx * dx + dy * dy + dz * dz;
        }
    }
    return sum / (3.0 * a.width() * a.height());
}

double psnr(const Image& a, const Image& b, ToneMap mode) {
    double e = mse(a, b, mode);
    if (e <= 1e-10) return 100.0;
    return std::fmin(100.0, 10.0 * std::log10(1.0 / e));
}

double psnr_rgb8(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    if (a.size() != b.size()) throw std::invalid_argument("buffers must have the same length");
    if (a.empty()) return 100.0;
    double sum = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        double d = (static_cast<double>(a[i]) - static_cast<double>(b[i])) / 255.0;
        sum += d * d;
    }
    double e = sum / static_cast<double>(a.size());
    return e <= 1e-10 ? 100.0 : std::fmin(100.0, 10.0 * std::log10(1.0 / e));
}

double mean_abs_error(const Image& a, const Image& b) {
    require_same_size(a, b);
    if (a.width() == 0 || a.height() == 0) return 0;
    double sum = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x) {
            Color d = a.at(x, y) - b.at(x, y);
            sum += std::fabs(d.x) + std::fabs(d.y) + std::fabs(d.z);
        }
    }
    return sum / (3.0 * a.width() * a.height());
}

}  // namespace prism
