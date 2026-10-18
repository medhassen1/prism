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
