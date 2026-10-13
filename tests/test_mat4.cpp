#include "harness.h"
#include "mat4.h"

using namespace prism;

static bool near(const Vec3& a, const Vec3& b, double eps = 1e-9) { return (a - b).length() < eps; }

TEST(mat4_identity_and_translate) {
    Mat4 i = Mat4::identity();
    CHECK(near(i.transform_point({1, 2, 3}), {1, 2, 3}));
    Mat4 t = Mat4::translate({1, 2, 3});
    CHECK(near(t.transform_point({1, 1, 1}), {2, 3, 4}));
    CHECK(near(t.transform_vector({1, 1, 1}), {1, 1, 1}));  // vectors ignore translation
}

TEST(mat4_scale_and_rotate) {
    CHECK(near(Mat4::scale({2, 3, 4}).transform_point({1, 1, 1}), {2, 3, 4}));
    CHECK(near(Mat4::rotate_z(kPi / 2).transform_point({1, 0, 0}), {0, 1, 0}));
    CHECK(near(Mat4::rotate_x(kPi / 2).transform_point({0, 1, 0}), {0, 0, 1}));
    CHECK(near(Mat4::rotate_y(kPi / 2).transform_point({0, 0, 1}), {1, 0, 0}));
}

TEST(mat4_multiplication_order) {
    // translate after scale: scale first, then move
    Mat4 m = Mat4::translate({10, 0, 0}) * Mat4::scale({2, 2, 2});
    CHECK(near(m.transform_point({1, 0, 0}), {12, 0, 0}));
    Mat4 n = Mat4::scale({2, 2, 2}) * Mat4::translate({10, 0, 0});
    CHECK(near(n.transform_point({1, 0, 0}), {22, 0, 0}));
}

TEST(mat4_inverse_round_trips) {
    Mat4 m = Mat4::translate({1, -2, 3}) * Mat4::rotate_y(0.7) * Mat4::scale({2, 1, 0.5});
    Mat4 inv = m.inverse();
    Vec3 p{0.3, -4, 9};
    CHECK(near(inv.transform_point(m.transform_point(p)), p, 1e-9));
    Mat4 prod = m * inv;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) CHECK_NEAR(prod.at(r, c), r == c ? 1.0 : 0.0, 1e-9);
}

TEST(mat4_singular_inverse_is_identity) {
    Mat4 z = Mat4::scale({0, 1, 1});
    Mat4 inv = z.inverse();
    CHECK_EQ(inv.at(0, 0), 1.0);
}

TEST(mat4_transpose) {
    Mat4 t = Mat4::translate({1, 2, 3}).transposed();
    CHECK_EQ(t.at(3, 0), 1.0);
    CHECK_EQ(t.at(3, 2), 3.0);
    CHECK_EQ(t.at(0, 3), 0.0);
}
