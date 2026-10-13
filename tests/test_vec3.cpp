#include "harness.h"
#include "interval.h"
#include "ray.h"
#include "rng.h"
#include "vec3.h"

using namespace prism;

TEST(vec3_arithmetic) {
    Vec3 a{1, 2, 3}, b{4, 5, 6};
    CHECK_EQ(a + b, Vec3(5, 7, 9));
    CHECK_EQ(b - a, Vec3(3, 3, 3));
    CHECK_EQ(a * 2, Vec3(2, 4, 6));
    CHECK_EQ(2 * a, Vec3(2, 4, 6));
    CHECK_EQ(a * b, Vec3(4, 10, 18));
    CHECK_EQ(b / 2, Vec3(2, 2.5, 3));
    CHECK_EQ(-a, Vec3(-1, -2, -3));
    CHECK_EQ(a[0] + a[1] + a[2], 6.0);
}

TEST(vec3_dot_cross_length) {
    Vec3 x{1, 0, 0}, y{0, 1, 0};
    CHECK_EQ(dot(x, y), 0.0);
    CHECK_EQ(cross(x, y), Vec3(0, 0, 1));
    CHECK_EQ(cross(y, x), Vec3(0, 0, -1));
    CHECK_NEAR(Vec3(3, 4, 0).length(), 5.0, 1e-12);
    CHECK_NEAR(unit(Vec3(0, 0, 9)).z, 1.0, 1e-12);
    CHECK(Vec3(1e-9, 0, 0).near_zero());
    CHECK(!Vec3(1e-3, 0, 0).near_zero());
}

TEST(vec3_reflect_refract) {
    Vec3 n{0, 1, 0};
    Vec3 r = reflect(Vec3(1, -1, 0), n);
    CHECK_EQ(r, Vec3(1, 1, 0));
    // normal incidence passes straight through regardless of eta
    Vec3 t = refract(Vec3(0, -1, 0), n, 1.0 / 1.5);
    CHECK_NEAR(t.x, 0.0, 1e-12);
    CHECK_NEAR(t.y, -1.0, 1e-12);
    // eta = 1 leaves the direction unchanged
    Vec3 u = unit(Vec3(1, -2, 0.5));
    Vec3 same = refract(u, n, 1.0);
    CHECK_NEAR((same - u).length(), 0.0, 1e-12);
}

TEST(ray_at) {
    Ray r({1, 2, 3}, {0, 0, 2});
    CHECK_EQ(r.at(0), Vec3(1, 2, 3));
    CHECK_EQ(r.at(1.5), Vec3(1, 2, 6));
}

TEST(interval_basics) {
    Interval i{0, 10};
    CHECK(i.contains(0) && i.contains(10));
    CHECK(!i.surrounds(0) && i.surrounds(5));
    CHECK_EQ(i.clamp(-3), 0.0);
    CHECK_EQ(i.clamp(42), 10.0);
    CHECK_EQ(i.size(), 10.0);
    CHECK(kEmptyInterval.empty());
    CHECK(!kUniverse.empty());
    CHECK_NEAR(degrees_to_radians(180), kPi, 1e-12);
}

TEST(rng_is_deterministic_and_uniform) {
    Rng a(42), b(42), c(43);
    for (int i = 0; i < 100; ++i) CHECK_EQ(a.next_u64(), b.next_u64());
    CHECK(a.next_u64() != c.next_u64());
    Rng r(7);
    double sum = 0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
        double u = r.uniform();
        CHECK(u >= 0.0 && u < 1.0);
        sum += u;
    }
    CHECK_NEAR(sum / n, 0.5, 0.01);
}

TEST(rng_sampling_helpers) {
    Rng r(3);
    for (int i = 0; i < 200; ++i) {
        CHECK(r.in_unit_sphere().length_squared() < 1.0);
        CHECK_NEAR(r.unit_vector().length(), 1.0, 1e-9);
        Vec3 d = r.in_unit_disk();
        CHECK(d.z == 0.0 && d.length_squared() < 1.0);
        CHECK(dot(r.on_hemisphere({0, 1, 0}), Vec3(0, 1, 0)) > 0);
    }
}

#include <sstream>

TEST(vec3_lerp_and_stream) {
    CHECK_EQ(lerp(Vec3(0, 0, 0), Vec3(10, 20, 30), 0.5), Vec3(5, 10, 15));
    CHECK_EQ(lerp(Vec3(1, 1, 1), Vec3(3, 3, 3), 0.0), Vec3(1, 1, 1));
    CHECK_EQ(lerp(Vec3(1, 1, 1), Vec3(3, 3, 3), 1.0), Vec3(3, 3, 3));
    std::ostringstream os;
    os << Vec3(1, 2.5, -3);
    CHECK_EQ(os.str(), std::string("(1, 2.5, -3)"));
}

TEST(vec3_compound_assignment_and_index) {
    Vec3 v{1, 2, 3};
    v += Vec3(1, 1, 1);
    v -= Vec3(0, 1, 0);
    v *= 2;
    v /= 4;
    CHECK_EQ(v, Vec3(1, 1, 2));
    v[1] = 9;
    CHECK_EQ(v.y, 9.0);
    CHECK(v != Vec3(1, 1, 2));
}
