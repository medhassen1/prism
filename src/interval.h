#pragma once
#include <limits>

namespace prism {

constexpr double kInfinity = std::numeric_limits<double>::infinity();
constexpr double kPi = 3.14159265358979323846;

constexpr double degrees_to_radians(double deg) { return deg * kPi / 180.0; }

/// A closed range of doubles; used for valid ray parameters.
struct Interval {
    double min = kInfinity;
    double max = -kInfinity;

    constexpr Interval() = default;
    constexpr Interval(double lo, double hi) : min(lo), max(hi) {}

    constexpr double size() const { return max - min; }
    constexpr bool contains(double x) const { return min <= x && x <= max; }
    constexpr bool surrounds(double x) const { return min < x && x < max; }
    constexpr double clamp(double x) const { return x < min ? min : (x > max ? max : x); }
    constexpr bool empty() const { return min > max; }
};

constexpr Interval kEmptyInterval{};
constexpr Interval kUniverse{-kInfinity, kInfinity};

}  // namespace prism
