#include "aabb.h"
#include "harness.h"

using namespace prism;

TEST(aabb_starts_empty_and_absorbs_points) {
    AABB b;
    CHECK(b.empty());
    CHECK_NEAR(b.surface_area(), 0, 1e-12);
    b.expand(Point3(1, 2, 3));
    CHECK(!b.empty());
    CHECK(b.lo == Point3(1, 2, 3));
    CHECK(b.hi == Point3(1, 2, 3));
    b.expand(Point3(-1, 5, 0));
    CHECK(b.lo == Point3(-1, 2, 0));
    CHECK(b.hi == Point3(1, 5, 3));
    CHECK(b.contains(Point3(0, 3, 1)));
    CHECK(!b.contains(Point3(0, 6, 1)));
}

TEST(aabb_merge_and_geometry) {
    AABB a(Point3(0, 0, 0), Point3(1, 1, 1));
    AABB b(Point3(2, -1, 0), Point3(3, 0.5, 4));
    AABB m = merge(a, b);
    CHECK(m.lo == Point3(0, -1, 0));
    CHECK(m.hi == Point3(3, 1, 4));
    CHECK_EQ(m.longest_axis(), 2);
    CHECK_NEAR(AABB(Point3(0, 0, 0), Point3(1, 2, 3)).surface_area(), 22, 1e-12);
    CHECK(merge(AABB(), a).lo == a.lo);
    CHECK(merge(a, AABB()).hi == a.hi);
    AABB p = a.padded(0.5);
    CHECK(p.lo == Point3(-0.5, -0.5, -0.5));
    CHECK(p.centroid() == Point3(0.5, 0.5, 0.5));
}

TEST(aabb_ray_slab_test) {
    AABB box(Point3(-1, -1, -1), Point3(1, 1, 1));
    CHECK(box.hit(Ray(Point3(0, 0, -5), Vec3(0, 0, 1)), Interval(0, kInfinity)));
    CHECK(!box.hit(Ray(Point3(3, 0, -5), Vec3(0, 0, 1)), Interval(0, kInfinity)));
    // Pointing away, and out of range.
    CHECK(!box.hit(Ray(Point3(0, 0, -5), Vec3(0, 0, -1)), Interval(0, kInfinity)));
    CHECK(!box.hit(Ray(Point3(0, 0, -5), Vec3(0, 0, 1)), Interval(0, 3)));
    // Starting inside.
    CHECK(box.hit(Ray(Point3(0, 0, 0), Vec3(1, 1, 1)), Interval(0.001, kInfinity)));
    // Axis-parallel rays rely on infinite reciprocals.
    CHECK(box.hit(Ray(Point3(0, 0.5, -5), Vec3(0, 0, 1)), Interval(0, kInfinity)));
    CHECK(!box.hit(Ray(Point3(0, 2, -5), Vec3(0, 0, 1)), Interval(0, kInfinity)));
}
