#pragma once
#include <array>
#include <cmath>

#include "interval.h"
#include "ray.h"
#include "vec3.h"

namespace prism {

/// Row-major 4x4 matrix for affine transforms of points and directions.
struct Mat4 {
    std::array<double, 16> m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

    double& at(int r, int c) { return m[r * 4 + c]; }
    double at(int r, int c) const { return m[r * 4 + c]; }

    static Mat4 identity() { return Mat4{}; }

    static Mat4 translate(const Vec3& t) {
        Mat4 r;
        r.at(0, 3) = t.x; r.at(1, 3) = t.y; r.at(2, 3) = t.z;
        return r;
    }
    static Mat4 scale(const Vec3& s) {
        Mat4 r;
        r.at(0, 0) = s.x; r.at(1, 1) = s.y; r.at(2, 2) = s.z;
        return r;
    }
    static Mat4 rotate_x(double rad) {
        Mat4 r;
        r.at(1, 1) = std::cos(rad); r.at(1, 2) = -std::sin(rad);
        r.at(2, 1) = std::sin(rad); r.at(2, 2) = std::cos(rad);
        return r;
    }
    static Mat4 rotate_y(double rad) {
        Mat4 r;
        r.at(0, 0) = std::cos(rad); r.at(0, 2) = std::sin(rad);
        r.at(2, 0) = -std::sin(rad); r.at(2, 2) = std::cos(rad);
        return r;
    }
    static Mat4 rotate_z(double rad) {
        Mat4 r;
        r.at(0, 0) = std::cos(rad); r.at(0, 1) = -std::sin(rad);
        r.at(1, 0) = std::sin(rad); r.at(1, 1) = std::cos(rad);
        return r;
    }

    Mat4 operator*(const Mat4& o) const {
        Mat4 r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                double s = 0;
                for (int k = 0; k < 4; ++k) s += at(i, k) * o.at(k, j);
                r.at(i, j) = s;
            }
        return r;
    }

    Mat4 transposed() const {
        Mat4 r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) r.at(i, j) = at(j, i);
        return r;
    }

    Point3 transform_point(const Point3& p) const {
        double w = at(3, 0) * p.x + at(3, 1) * p.y + at(3, 2) * p.z + at(3, 3);
        Point3 q{at(0, 0) * p.x + at(0, 1) * p.y + at(0, 2) * p.z + at(0, 3),
                 at(1, 0) * p.x + at(1, 1) * p.y + at(1, 2) * p.z + at(1, 3),
                 at(2, 0) * p.x + at(2, 1) * p.y + at(2, 2) * p.z + at(2, 3)};
        return w == 1.0 ? q : q / w;
    }
    Vec3 transform_vector(const Vec3& v) const {
        return {at(0, 0) * v.x + at(0, 1) * v.y + at(0, 2) * v.z,
                at(1, 0) * v.x + at(1, 1) * v.y + at(1, 2) * v.z,
                at(2, 0) * v.x + at(2, 1) * v.y + at(2, 2) * v.z};
    }

    /// General inverse by Gauss-Jordan elimination; returns identity if singular.
    Mat4 inverse() const {
        double a[4][8];
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                a[i][j] = at(i, j);
                a[i][j + 4] = i == j ? 1.0 : 0.0;
            }
        for (int col = 0; col < 4; ++col) {
            int pivot = col;
            for (int r = col + 1; r < 4; ++r)
                if (std::fabs(a[r][col]) > std::fabs(a[pivot][col])) pivot = r;
            if (std::fabs(a[pivot][col]) < 1e-14) return Mat4{};
            if (pivot != col)
                for (int j = 0; j < 8; ++j) std::swap(a[pivot][j], a[col][j]);
            double d = a[col][col];
            for (int j = 0; j < 8; ++j) a[col][j] /= d;
            for (int r = 0; r < 4; ++r) {
                if (r == col) continue;
                double f = a[r][col];
                for (int j = 0; j < 8; ++j) a[r][j] -= f * a[col][j];
            }
        }
        Mat4 inv;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) inv.at(i, j) = a[i][j + 4];
        return inv;
    }
};

}  // namespace prism
