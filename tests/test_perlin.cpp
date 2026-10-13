#include <cmath>

#include "harness.h"
#include "perlin.h"
#include "rng.h"

using namespace prism;

TEST(perlin_is_deterministic_across_instances) {
    Perlin a, b;
    for (int i = 0; i < 50; ++i) {
        Point3 p{i * 0.37, i * 0.11 - 3, i * 0.73};
        CHECK_EQ(a.noise(p), b.noise(p));
        CHECK_EQ(a.turbulence(p, 5), b.turbulence(p, 5));
    }
}

TEST(perlin_is_zero_on_lattice_points_and_bounded) {
    Perlin n;
    for (int x = -3; x <= 3; ++x)
        for (int y = -3; y <= 3; ++y) CHECK_NEAR(n.noise({double(x), double(y), 2.0}), 0, 1e-12);
    Rng rng(4);
    double lo = 9, hi = -9;
    for (int i = 0; i < 20000; ++i) {
        double v = n.noise(rng.vec(-50, 50));
        lo = std::fmin(lo, v);
        hi = std::fmax(hi, v);
    }
    CHECK(lo >= -1.2 && hi <= 1.2);
    CHECK(lo < -0.3 && hi > 0.3);  // it actually varies
}

TEST(perlin_is_continuous) {
    Perlin n;
    Rng rng(8);
    for (int i = 0; i < 2000; ++i) {
        Point3 p = rng.vec(-20, 20);
        double d = std::fabs(n.noise(p) - n.noise(p + Vec3(1e-5, 1e-5, 1e-5)));
        CHECK(d < 1e-3);
    }
}

TEST(perlin_turbulence_is_non_negative_and_grows_with_octaves) {
    Perlin n;
    Rng rng(12);
    double sum1 = 0, sum7 = 0;
    for (int i = 0; i < 3000; ++i) {
        Point3 p = rng.vec(-30, 30);
        double t1 = n.turbulence(p, 1), t7 = n.turbulence(p, 7);
        CHECK(t1 >= 0 && t7 >= 0);
        sum1 += t1;
        sum7 += t7;
    }
    CHECK(sum7 > sum1 * 0.9);
}
