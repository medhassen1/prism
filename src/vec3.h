#pragma once
#include <cmath>
#include <ostream>

namespace prism {

struct Vec3 {
    double x = 0, y = 0, z = 0;

    constexpr Vec3() = default;
    constexpr Vec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}

    constexpr Vec3 operator-() const { return {-x, -y, -z}; }
    constexpr double operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
    double& operator[](int i) { return i == 0 ? x : (i == 1 ? y : z); }

    constexpr Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    constexpr Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    constexpr Vec3& operator*=(double t) { x *= t; y *= t; z *= t; return *this; }
    constexpr Vec3& operator/=(double t) { return *this *= 1.0 / t; }

    constexpr double length_squared() const { return x * x + y * y + z * z; }
    double length() const { return std::sqrt(length_squared()); }
    bool near_zero(double eps = 1e-8) const {
        return std::fabs(x) < eps && std::fabs(y) < eps && std::fabs(z) < eps;
    }
};

using Point3 = Vec3;
using Color = Vec3;

constexpr Vec3 operator+(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
constexpr Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
constexpr Vec3 operator*(const Vec3& a, const Vec3& b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
constexpr Vec3 operator*(double t, const Vec3& v) { return {t * v.x, t * v.y, t * v.z}; }
constexpr Vec3 operator*(const Vec3& v, double t) { return t * v; }
constexpr Vec3 operator/(const Vec3& v, double t) { return (1.0 / t) * v; }
constexpr bool operator==(const Vec3& a, const Vec3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
constexpr bool operator!=(const Vec3& a, const Vec3& b) { return !(a == b); }

constexpr double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline Vec3 unit(const Vec3& v) { return v / v.length(); }

/// Mirror `v` about the unit normal `n`.
constexpr Vec3 reflect(const Vec3& v, const Vec3& n) { return v - 2 * dot(v, n) * n; }

/// Snell refraction of unit vector `uv`; `eta` is the ratio n_in / n_out.
inline Vec3 refract(const Vec3& uv, const Vec3& n, double eta) {
    double cos_theta = std::fmin(dot(-uv, n), 1.0);
    Vec3 perp = eta * (uv + cos_theta * n);
    Vec3 parallel = -std::sqrt(std::fabs(1.0 - perp.length_squared())) * n;
    return perp + parallel;
}

constexpr Vec3 lerp(const Vec3& a, const Vec3& b, double t) { return (1.0 - t) * a + t * b; }

inline std::ostream& operator<<(std::ostream& os, const Vec3& v) {
    return os << "(" << v.x << ", " << v.y << ", " << v.z << ")";
}

}  // namespace prism
