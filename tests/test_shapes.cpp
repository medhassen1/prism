#include <memory>

#include "box.h"
#include "harness.h"
#include "hittable_list.h"
#include "instance.h"
#include "plane.h"
#include "sphere.h"
#include "triangle.h"

using namespace prism;

static std::shared_ptr<Material> mat() { return std::make_shared<Lambertian>(Color(0.5, 0.5, 0.5)); }
static const Interval kRange{0.001, kInfinity};

TEST(sphere_hit_and_miss) {
    Sphere s({0, 0, -5}, 1, mat());
    HitRecord rec;
    CHECK(s.hit(Ray({0, 0, 0}, {0, 0, -1}), kRange, rec));
    CHECK_NEAR(rec.t, 4.0, 1e-9);
    CHECK_NEAR(rec.normal.z, 1.0, 1e-9);
    CHECK(rec.front_face);
    CHECK(!s.hit(Ray({0, 3, 0}, {0, 0, -1}), kRange, rec));
    CHECK(!s.hit(Ray({0, 0, 0}, {0, 0, 1}), kRange, rec));  // sphere is behind
}

TEST(sphere_from_inside_flips_normal) {
    Sphere s({0, 0, 0}, 2, mat());
    HitRecord rec;
    CHECK(s.hit(Ray({0, 0, 0}, {1, 0, 0}), kRange, rec));
    CHECK_NEAR(rec.t, 2.0, 1e-9);
    CHECK(!rec.front_face);
    CHECK_NEAR(rec.normal.x, -1.0, 1e-9);
}

TEST(sphere_respects_interval) {
    Sphere s({0, 0, -5}, 1, mat());
    HitRecord rec;
    CHECK(!s.hit(Ray({0, 0, 0}, {0, 0, -1}), Interval(0.001, 3.5), rec));
    CHECK(s.hit(Ray({0, 0, 0}, {0, 0, -1}), Interval(4.5, 10), rec));
    CHECK_NEAR(rec.t, 6.0, 1e-9);  // near root excluded, far root used
}

TEST(sphere_uv_in_unit_square) {
    Sphere s({0, 0, 0}, 1, mat());
    HitRecord rec;
    CHECK(s.hit(Ray({0, 5, 0}, {0, -1, 0}), kRange, rec));
    CHECK(rec.u >= 0 && rec.u <= 1);
    CHECK_NEAR(rec.v, 1.0, 1e-9);  // v runs 0 at the south pole to 1 at the north pole
}

TEST(plane_hit) {
    Plane p({0, -1, 0}, {0, 1, 0}, mat());
    HitRecord rec;
    CHECK(p.hit(Ray({0, 1, 0}, {0, -1, 0}), kRange, rec));
    CHECK_NEAR(rec.t, 2.0, 1e-9);
    CHECK_NEAR(rec.normal.y, 1.0, 1e-9);
    CHECK(!p.hit(Ray({0, 1, 0}, {1, 0, 0}), kRange, rec));   // parallel
    CHECK(!p.hit(Ray({0, 1, 0}, {0, 1, 0}), kRange, rec));   // pointing away
}

TEST(triangle_hit_edges_and_miss) {
    Triangle t({0, 0, 0}, {1, 0, 0}, {0, 1, 0}, mat());
    HitRecord rec;
    CHECK(t.hit(Ray({0.25, 0.25, 1}, {0, 0, -1}), kRange, rec));
    CHECK_NEAR(rec.t, 1.0, 1e-9);
    CHECK_NEAR(rec.u, 0.25, 1e-9);
    CHECK_NEAR(rec.v, 0.25, 1e-9);
    CHECK(!t.hit(Ray({0.75, 0.75, 1}, {0, 0, -1}), kRange, rec));
    CHECK(!t.hit(Ray({-0.1, 0.2, 1}, {0, 0, -1}), kRange, rec));
    CHECK(!t.hit(Ray({0.2, 0.2, 1}, {1, 0, 0}), kRange, rec));
    // double sided: from behind
    CHECK(t.hit(Ray({0.25, 0.25, -1}, {0, 0, 1}), kRange, rec));
    CHECK(!rec.front_face);
}

TEST(box_faces_and_normals) {
    Box b({-1, -1, -1}, {1, 1, 1}, mat());
    HitRecord rec;
    CHECK(b.hit(Ray({0, 0, 5}, {0, 0, -1}), kRange, rec));
    CHECK_NEAR(rec.t, 4.0, 1e-9);
    CHECK_NEAR(rec.normal.z, 1.0, 1e-9);
    CHECK(b.hit(Ray({-5, 0.2, 0}, {1, 0, 0}), kRange, rec));
    CHECK_NEAR(rec.normal.x, -1.0, 1e-9);
    CHECK(b.hit(Ray({0, 5, 0.3}, {0, -1, 0}), kRange, rec));
    CHECK_NEAR(rec.normal.y, 1.0, 1e-9);
    CHECK(!b.hit(Ray({0, 5, 0}, {1, 0, 0}), kRange, rec));
    CHECK(!b.hit(Ray({0, 0, 5}, {0, 0, 1}), kRange, rec));
}

TEST(box_hit_from_inside) {
    Box b({-1, -1, -1}, {1, 1, 1}, mat());
    HitRecord rec;
    CHECK(b.hit(Ray({0, 0, 0}, {0, 1, 0}), kRange, rec));
    CHECK_NEAR(rec.t, 1.0, 1e-9);
    CHECK(!rec.front_face);
    CHECK_NEAR(rec.normal.y, -1.0, 1e-9);  // flipped to face the ray
}

TEST(instance_translates_and_rotates) {
    auto s = std::make_shared<Sphere>(Point3(0, 0, 0), 1, mat());
    Instance moved(s, Mat4::translate({0, 0, -10}));
    HitRecord rec;
    CHECK(moved.hit(Ray({0, 0, 0}, {0, 0, -1}), kRange, rec));
    CHECK_NEAR(rec.t, 9.0, 1e-9);
    CHECK_NEAR(rec.p.z, -9.0, 1e-9);

    auto box = std::make_shared<Box>(Point3(-1, -1, -1), Point3(1, 1, 1), mat());
    Instance spun(box, Mat4::rotate_y(kPi / 4));
    // A rotated unit box has its corner reaching sqrt(2) along +x
    CHECK(spun.hit(Ray({5, 0, 0}, {-1, 0, 0}), kRange, rec));
    CHECK_NEAR(rec.p.x, std::sqrt(2.0), 1e-9);
    CHECK_NEAR(rec.normal.length(), 1.0, 1e-9);
}

TEST(instance_scale_keeps_t_consistent) {
    auto s = std::make_shared<Sphere>(Point3(0, 0, 0), 1, mat());
    Instance big(s, Mat4::scale({3, 3, 3}));
    HitRecord rec;
    CHECK(big.hit(Ray({0, 0, 10}, {0, 0, -1}), kRange, rec));
    CHECK_NEAR(rec.t, 7.0, 1e-9);
    CHECK_NEAR(rec.p.z, 3.0, 1e-9);
}

TEST(hittable_list_returns_closest) {
    HittableList list;
    list.add(std::make_shared<Sphere>(Point3(0, 0, -10), 1, mat()));
    list.add(std::make_shared<Sphere>(Point3(0, 0, -4), 1, mat()));
    list.add(std::make_shared<Sphere>(Point3(0, 0, -7), 1, mat()));
    CHECK_EQ(list.size(), size_t(3));
    HitRecord rec;
    CHECK(list.hit(Ray({0, 0, 0}, {0, 0, -1}), kRange, rec));
    CHECK_NEAR(rec.t, 3.0, 1e-9);
    CHECK(!list.hit(Ray({0, 5, 0}, {0, 0, -1}), kRange, rec));
    list.clear();
    CHECK(!list.hit(Ray({0, 0, 0}, {0, 0, -1}), kRange, rec));
}

#include "cylinder.h"
#include "disk.h"

TEST(disk_hit_inside_and_outside_radius) {
    Disk d({0, 0, 0}, {0, 1, 0}, 1.0, mat());
    HitRecord rec;
    CHECK(d.hit(Ray({0.5, 3, 0}, {0, -1, 0}), kRange, rec));
    CHECK_NEAR(rec.t, 3.0, 1e-9);
    CHECK_NEAR(rec.u, 0.5, 1e-9);
    CHECK(!d.hit(Ray({1.2, 3, 0}, {0, -1, 0}), kRange, rec));
    CHECK(!d.hit(Ray({0, 3, 0}, {1, 0, 0}), kRange, rec));
}

TEST(disk_annulus_has_a_hole) {
    Disk ring({0, 0, 0}, {0, 1, 0}, 2.0, mat(), 1.0);
    HitRecord rec;
    CHECK(!ring.hit(Ray({0.5, 3, 0}, {0, -1, 0}), kRange, rec));
    CHECK(ring.hit(Ray({1.5, 3, 0}, {0, -1, 0}), kRange, rec));
    CHECK(!ring.hit(Ray({2.5, 3, 0}, {0, -1, 0}), kRange, rec));
}

TEST(cylinder_side_hit_and_normal) {
    Cylinder c({0, 0, 0}, 1.0, 2.0, false, mat());
    HitRecord rec;
    CHECK(c.hit(Ray({5, 1, 0}, {-1, 0, 0}), kRange, rec));
    CHECK_NEAR(rec.t, 4.0, 1e-9);
    CHECK_NEAR(rec.normal.x, 1.0, 1e-9);
    CHECK_NEAR(rec.normal.y, 0.0, 1e-9);
    CHECK(!c.hit(Ray({5, 2.5, 0}, {-1, 0, 0}), kRange, rec));  // above the top
    CHECK(!c.hit(Ray({5, -0.5, 0}, {-1, 0, 0}), kRange, rec)); // below the base
    CHECK(!c.hit(Ray({5, 1, 1.5}, {-1, 0, 0}), kRange, rec));  // beside it
}

TEST(cylinder_open_ends_let_rays_through_but_caps_block) {
    Cylinder open({0, 0, 0}, 1.0, 2.0, false, mat());
    Cylinder closed({0, 0, 0}, 1.0, 2.0, true, mat());
    HitRecord rec;
    Ray down({0, 5, 0}, {0, -1, 0});
    CHECK(!open.hit(down, kRange, rec));
    CHECK(closed.hit(down, kRange, rec));
    CHECK_NEAR(rec.t, 3.0, 1e-9);
    CHECK_NEAR(rec.normal.y, 1.0, 1e-9);
    CHECK(closed.hit(Ray({0, -5, 0}, {0, 1, 0}), kRange, rec));
    CHECK_NEAR(rec.normal.y, -1.0, 1e-9);
}

TEST(cylinder_from_inside_sees_inner_wall) {
    Cylinder c({0, 0, 0}, 1.0, 2.0, false, mat());
    HitRecord rec;
    CHECK(c.hit(Ray({0, 1, 0}, {1, 0, 0}), kRange, rec));
    CHECK_NEAR(rec.t, 1.0, 1e-9);
    CHECK(!rec.front_face);
    CHECK_NEAR(rec.normal.x, -1.0, 1e-9);
}

TEST(cylinder_rotated_with_instance) {
    auto cyl = std::make_shared<Cylinder>(Point3(0, 0, 0), 0.5, 4.0, true, mat());
    Instance lying(cyl, Mat4::rotate_z(kPi / 2));  // axis now along -X
    HitRecord rec;
    CHECK(lying.hit(Ray({-10, 0, 0}, {1, 0, 0}), kRange, rec));
    CHECK_NEAR(rec.p.x, -4.0, 1e-9);  // the far cap, since the axis runs from 0 to -4
    CHECK(lying.hit(Ray({0, 5, 0}, {0, -1, 0}), kRange, rec));
}

TEST(shape_accessors) {
    Sphere s({1, 2, 3}, 4, mat());
    CHECK_EQ(s.center(), Vec3(1, 2, 3));
    CHECK_EQ(s.radius(), 4.0);
    Sphere negative({0, 0, 0}, -2, mat());
    CHECK_EQ(negative.radius(), 0.0);  // clamped instead of inverting
    Triangle t({0, 0, 0}, {2, 0, 0}, {0, 2, 0}, mat());
    CHECK_EQ(t.b(), Vec3(2, 0, 0));
    CHECK_EQ(t.c(), Vec3(0, 2, 0));
    CHECK_EQ(t.normal(), Vec3(0, 0, 1));
    Box b({3, -1, 2}, {-3, 1, -2}, mat());  // corners given in any order
    CHECK_EQ(b.min(), Vec3(-3, -1, -2));
    CHECK_EQ(b.max(), Vec3(3, 1, 2));
}
