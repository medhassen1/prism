#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "interval.h"
#include "vec3.h"

namespace prism {

enum class ToneMap { kNone, kReinhard, kAces };

inline double luminance(const Color& c) { return 0.2126 * c.x + 0.7152 * c.y + 0.0722 * c.z; }

/// Compress HDR radiance into [0, 1] before gamma encoding.
inline Color tone_map(const Color& c, ToneMap mode) {
    switch (mode) {
        case ToneMap::kNone:
            return c;
        case ToneMap::kReinhard:
            return {c.x / (1 + c.x), c.y / (1 + c.y), c.z / (1 + c.z)};
        case ToneMap::kAces: {
            auto f = [](double x) {
                const double a = 2.51, b = 0.03, cc = 2.43, d = 0.59, e = 0.14;
                return std::clamp((x * (a * x + b)) / (x * (cc * x + d) + e), 0.0, 1.0);
            };
            return {f(c.x), f(c.y), f(c.z)};
        }
    }
    return c;
}

inline double linear_to_gamma(double x) { return x > 0 ? std::sqrt(x) : 0; }

/// Linear radiance -> 8-bit sRGB-ish (gamma 2.0) channel.
inline uint8_t to_byte(double linear) {
    static const Interval intensity(0.0, 0.999);
    return static_cast<uint8_t>(256 * intensity.clamp(linear_to_gamma(linear)));
}

struct Rgb8 {
    uint8_t r, g, b;
    bool operator==(const Rgb8& o) const { return r == o.r && g == o.g && b == o.b; }
};

inline Rgb8 encode(const Color& c, ToneMap mode = ToneMap::kNone) {
    Color t = tone_map(c, mode);
    return {to_byte(t.x), to_byte(t.y), to_byte(t.z)};
}

}  // namespace prism
