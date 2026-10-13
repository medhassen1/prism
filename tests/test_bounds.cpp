#include "box.h"
#include "cylinder.h"
#include "disk.h"
#include "harness.h"
#include "hittable_list.h"
#include "instance.h"
#include "plane.h"
#include "sphere.h"
#include "triangle.h"

using namespace prism;

static std::shared_ptr<Material> mat() { return std::make_shared<Lambertian>(Color(0.5, 0.5, 0.5)); }

TEST(bounds_of_primitive_shapes) {
    AABB b;
    Sphere s(Point3(1, 2, 3), 2, mat());
    CHECK(s.bounding_box(b));
    CHECK(b.lo == Point3(-1, 0, 1));
    CHECK(b.hi == Point3(3, 4, 5));

    Triangle t(Point3(0, 0, 0), Point3(2, 0, 0), Point3(0, 3, 0), mat());
    CHECK(t.bounding_box(b));
    CHECK(b.lo.z < 0 && b.hi.z > 0);  // padded, so a flat triangle still has thickness
    CHECK_NEAR(b.hi.x, 2, 1e-5);
    CHECK_NEAR(b.hi.y, 3, 1e-5);

    Box bx(Point3(3, 1, 0), Point3(-1, 2, 5), mat());
    CHECK(bx.bounding_box(b));
    CHECK_NEAR(b.lo.x, -1, 1e-6);
    CHECK_NEAR(b.hi.z, 5, 1e-6);

    Cylinder cy(Point3(0, 1, 0), 0.5, 2, true, mat());
    CHECK(cy.bounding_box(b));
    CHECK_NEAR(b.lo.y, 1, 1e-6);
    CHECK_NEAR(b.hi.y, 3, 1e-6);
    CHECK_NEAR(b.hi.x, 0.5, 1e-6);
}

TEST(disk_bound_is_flat_along_its_normal) {
    AABB b;
    Disk d(Point3(0, 1, 0), Vec3(0, 1, 0), 2, mat());
    CHECK(d.bounding_box(b));
    CHECK_NEAR(b.hi.x - b.lo.x, 4, 1e-4);
    CHECK(b.hi.y - b.lo.y < 1e-4);
}

TEST(planes_are_unbounded) {
    AABB b;
    Plane p(Point3(0, 0, 0), Vec3(0, 1, 0), mat());
    CHECK(!p.bounding_box(b));
}

TEST(instance_bounds_follow_the_transform) {
    auto sphere = std::make_shared<Sphere>(Point3(0, 0, 0), 1, mat());
    Instance moved(sphere, Mat4::translate(Vec3(5, 0, 0)));
    AABB b;
    CHECK(moved.bounding_box(b));
    CHECK_NEAR(b.lo.x, 4, 1e-9);
    CHECK_NEAR(b.hi.x, 6, 1e-9);

    auto box = std::make_shared<Box>(Point3(-1, -1, -1), Point3(1, 1, 1), mat());
    Instance spun(box, Mat4::rotate_y(degrees_to_radians(45)));
    CHECK(spun.bounding_box(b));
    CHECK_NEAR(b.hi.x, std::sqrt(2.0), 1e-6);  // a rotated cube grows in x and z
    CHECK_NEAR(b.hi.y, 1, 1e-6);

    auto plane = std::make_shared<Plane>(Point3(0, 0, 0), Vec3(0, 1, 0), mat());
    CHECK(!Instance(plane, Mat4::translate(Vec3(0, 1, 0))).bounding_box(b));
}

TEST(list_bounds_union_children_and_fail_when_any_is_unbounded) {
    HittableList list;
    AABB none;
    CHECK(!list.bounding_box(none));  // an empty list has no bound
    list.add(std::make_shared<Sphere>(Point3(-2, 0, 0), 1, mat()));
    list.add(std::make_shared<Sphere>(Point3(2, 0, 0), 1, mat()));
    AABB b;
    CHECK(list.bounding_box(b));
    CHECK_NEAR(b.lo.x, -3, 1e-9);
    CHECK_NEAR(b.hi.x, 3, 1e-9);
    list.add(std::make_shared<Plane>(Point3(0, 0, 0), Vec3(0, 1, 0), mat()));
    CHECK(!list.bounding_box(b));
    CHECK_EQ(list.size(), size_t(3));
}
