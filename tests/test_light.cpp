#include <stdexcept>

#include "harness.h"
#include "light.h"

using namespace prism;

TEST(point_light_falls_off_with_distance_squared) {
    PointLight light({0, 4, 0}, {8, 8, 8});
    Rng rng(1);
    LightSample s;
    CHECK(light.sample({0, 0, 0}, rng, s));
    CHECK_EQ(s.to_light, Vec3(0, 1, 0));
    CHECK_NEAR(s.distance, 4.0, 1e-12);
    CHECK_NEAR(s.radiance.x, 0.5, 1e-12);
    CHECK(light.sample({0, 2, 0}, rng, s));
    CHECK_NEAR(s.radiance.x, 2.0, 1e-12);
}

TEST(point_light_at_the_surface_does_not_blow_up) {
    PointLight light({1, 1, 1}, {1, 1, 1});
    Rng rng(1);
    LightSample s;
    CHECK(light.sample({1, 1, 1}, rng, s));
    CHECK(std::isfinite(s.radiance.x));
}

TEST(spot_light_cone_fades_between_inner_and_outer_angles) {
    SpotLight spot({0, 0, 0}, {0, -1, 0}, {1, 1, 1}, 20, 40);
    CHECK_NEAR(spot.falloff({0, -1, 0}), 1.0, 1e-12);
    CHECK_NEAR(spot.falloff({std::sin(degrees_to_radians(10)), -std::cos(degrees_to_radians(10)), 0}), 1.0, 1e-12);
    double mid = spot.falloff({std::sin(degrees_to_radians(30)), -std::cos(degrees_to_radians(30)), 0});
    CHECK(mid > 0.05 && mid < 0.95);
    CHECK_NEAR(spot.falloff({std::sin(degrees_to_radians(45)), -std::cos(degrees_to_radians(45)), 0}), 0.0, 1e-12);
    CHECK_NEAR(spot.falloff({0, 1, 0}), 0.0, 1e-12);
}

TEST(spot_light_only_reaches_points_inside_its_cone) {
    SpotLight spot({0, 3, 0}, {0, 0, 0}, {9, 9, 9}, 10, 20);
    Rng rng(1);
    LightSample s;
    CHECK(spot.sample({0, 0, 0}, rng, s));
    CHECK_NEAR(s.radiance.x, 1.0, 1e-12);
    CHECK(!spot.sample({5, 0, 0}, rng, s));
    CHECK(!spot.sample({0, 6, 0}, rng, s));
}

TEST(spot_light_rejects_bad_parameters) {
    bool threw = false;
    try { SpotLight({0, 0, 0}, {0, 0, 0}, {1, 1, 1}, 10, 20); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
    threw = false;
    try { SpotLight({0, 0, 0}, {0, 1, 0}, {1, 1, 1}, 30, 20); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
    threw = false;
    try { SpotLight({0, 0, 0}, {0, 1, 0}, {1, 1, 1}, 10, 200); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

TEST(quad_light_irradiance_matches_the_small_source_approximation) {
    // A 0.2 x 0.2 emitter 5 units above the origin: E ~ L * A / h^2.
    QuadLight quad({-0.1, 5, -0.1}, {0.2, 0, 0}, {0, 0, 0.2}, {10, 10, 10});
    CHECK_NEAR(quad.area(), 0.04, 1e-12);
    Rng rng(9);
    double sum = 0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
        LightSample s;
        CHECK(quad.sample({0, 0, 0}, rng, s));
        sum += s.radiance.x;
    }
    double expected = 10.0 * 0.04 / 25.0;
    CHECK_NEAR(sum / n, expected, expected * 0.01);
}

TEST(quad_light_is_two_sided_and_skips_edge_on_views) {
    QuadLight quad({-1, 0, -1}, {2, 0, 0}, {0, 0, 2}, {1, 1, 1});
    Rng rng(2);
    LightSample s;
    CHECK(quad.sample({0, 3, 0}, rng, s));
    CHECK(quad.sample({0, -3, 0}, rng, s));
    CHECK(!quad.sample({50, 0, 0.0}, rng, s));  // in the plane of the quad
}

TEST(quad_light_rejects_degenerate_edges) {
    bool threw = false;
    try { QuadLight({0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {1, 1, 1}); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}
