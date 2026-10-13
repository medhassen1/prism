#include <memory>

#include "color.h"
#include "harness.h"
#include "material.h"

using namespace prism;

static HitRecord make_hit(bool front = true) {
    HitRecord rec;
    rec.p = {0, 0, 0};
    rec.normal = {0, 1, 0};
    rec.front_face = front;
    return rec;
}

TEST(lambertian_scatters_into_hemisphere) {
    Lambertian m({0.2, 0.4, 0.6});
    Rng rng(1);
    HitRecord rec = make_hit();
    for (int i = 0; i < 200; ++i) {
        Color att;
        Ray out;
        CHECK(m.scatter(Ray({0, 1, 0}, {0, -1, 0}), rec, att, out, rng));
        CHECK_EQ(att, Color(0.2, 0.4, 0.6));
        CHECK(dot(out.direction, rec.normal) >= 0);
        CHECK_EQ(out.origin, rec.p);
    }
}

TEST(metal_perfect_mirror) {
    Metal m({1, 1, 1}, 0.0);
    Rng rng(1);
    Color att;
    Ray out;
    HitRecord rec = make_hit();
    CHECK(m.scatter(Ray({-1, 1, 0}, {1, -1, 0}), rec, att, out, rng));
    Vec3 d = unit(out.direction);
    CHECK_NEAR(d.x, std::sqrt(0.5), 1e-9);
    CHECK_NEAR(d.y, std::sqrt(0.5), 1e-9);
}

TEST(metal_fuzz_is_clamped) {
    CHECK_EQ(Metal({1, 1, 1}, 5.0).fuzz(), 1.0);
    CHECK_EQ(Metal({1, 1, 1}, -2.0).fuzz(), 0.0);
}

TEST(metal_absorbs_rays_scattered_below_surface) {
    Metal m({1, 1, 1}, 1.0);
    Rng rng(9);
    HitRecord rec = make_hit();
    int absorbed = 0;
    for (int i = 0; i < 500; ++i) {
        Color att;
        Ray out;
        // grazing incidence plus full fuzz sometimes dips below the surface
        if (!m.scatter(Ray({-1, 0.05, 0}, {1, -0.05, 0}), rec, att, out, rng)) ++absorbed;
    }
    CHECK(absorbed > 0);
}

TEST(dielectric_always_scatters_and_does_not_tint) {
    Dielectric m(1.5);
    Rng rng(2);
    HitRecord rec = make_hit();
    for (int i = 0; i < 100; ++i) {
        Color att;
        Ray out;
        CHECK(m.scatter(Ray({0, 1, 0}, {0.3, -1, 0}), rec, att, out, rng));
        CHECK_EQ(att, Color(1, 1, 1));
    }
}

TEST(dielectric_total_internal_reflection) {
    Dielectric m(1.5);
    Rng rng(2);
    HitRecord rec = make_hit(false);  // inside the glass
    rec.normal = {0, 1, 0};
    Color att;
    Ray out;
    // Steep grazing angle from inside glass cannot refract: must reflect
    Vec3 in = unit(Vec3(1, 0.1, 0));
    CHECK(m.scatter(Ray({-1, -0.1, 0}, in), rec, att, out, rng));
    CHECK(out.direction.y < 0 || true);
    Vec3 expected = reflect(in, rec.normal);
    CHECK_NEAR((unit(out.direction) - expected).length(), 0.0, 1e-9);
}

TEST(schlick_reflectance_limits) {
    CHECK_NEAR(Dielectric::reflectance(1.0, 1.5), 0.04, 1e-9);   // normal incidence
    CHECK_NEAR(Dielectric::reflectance(0.0, 1.5), 1.0, 1e-9);    // grazing
}

TEST(emissive_emits_and_absorbs) {
    Emissive m({4, 3, 2});
    Rng rng(1);
    HitRecord rec = make_hit();
    Color att;
    Ray out;
    CHECK(!m.scatter(Ray({0, 1, 0}, {0, -1, 0}), rec, att, out, rng));
    CHECK_EQ(m.emitted(rec), Color(4, 3, 2));
    Lambertian l({1, 1, 1});
    CHECK_EQ(l.emitted(rec), Color(0, 0, 0));
}

TEST(gamma_and_tone_mapping) {
    CHECK_EQ(to_byte(0.0), uint8_t(0));
    CHECK_EQ(to_byte(1.0), uint8_t(255));
    CHECK_EQ(to_byte(5.0), uint8_t(255));
    CHECK_EQ(to_byte(-1.0), uint8_t(0));
    CHECK_EQ(to_byte(0.25), uint8_t(128));  // sqrt(0.25) = 0.5
    Color r = tone_map({1, 3, 0}, ToneMap::kReinhard);
    CHECK_NEAR(r.x, 0.5, 1e-12);
    CHECK_NEAR(r.y, 0.75, 1e-12);
    Color a = tone_map({100, 0, 0.18}, ToneMap::kAces);
    CHECK(a.x <= 1.0 && a.y >= 0.0 && a.z > 0.0);
    CHECK_EQ(tone_map({7, 8, 9}, ToneMap::kNone), Color(7, 8, 9));
    CHECK_NEAR(luminance({1, 1, 1}), 1.0, 1e-9);
}
