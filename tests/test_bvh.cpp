#include <stdexcept>

#include "bvh.h"
#include "harness.h"
#include "hittable_list.h"
#include "plane.h"
#include "rng.h"
#include "sphere.h"
#include "triangle.h"

using namespace prism;

namespace {

std::shared_ptr<Material> mat() { return std::make_shared<Lambertian>(Color(0.5, 0.5, 0.5)); }

std::vector<std::shared_ptr<Hittable>> random_spheres(int n, uint64_t seed) {
    Rng rng(seed);
    auto m = mat();
    std::vector<std::shared_ptr<Hittable>> out;
    for (int i = 0; i < n; ++i) {
        Point3 c{rng.uniform(-20, 20), rng.uniform(-20, 20), rng.uniform(-20, 20)};
        out.push_back(std::make_shared<Sphere>(c, rng.uniform(0.2, 1.5), m));
    }
    return out;
}

}  // namespace

TEST(bvh_matches_brute_force_on_random_spheres) {
    auto objects = random_spheres(400, 11);
    HittableList brute;
    for (auto& o : objects) brute.add(o);
    BVH bvh(objects);

    Rng rng(99);
    int hits = 0;
    for (int i = 0; i < 3000; ++i) {
        Ray r(Point3(rng.uniform(-30, 30), rng.uniform(-30, 30), rng.uniform(-30, 30)),
              rng.unit_vector());
        HitRecord a, b;
        bool ha = brute.hit(r, Interval(0.001, kInfinity), a);
        bool hb = bvh.hit(r, Interval(0.001, kInfinity), b);
        CHECK_EQ(ha, hb);
        if (ha && hb) {
            ++hits;
            CHECK_NEAR(a.t, b.t, 1e-12);
            CHECK(a.material == b.material);
            CHECK_NEAR(a.normal.x, b.normal.x, 1e-12);
        }
    }
    CHECK(hits > 300);  // the scene is dense enough that many rays hit
}

TEST(bvh_respects_the_ray_interval) {
    auto objects = random_spheres(50, 5);
    BVH bvh(objects);
    HitRecord rec;
    Ray r(Point3(0, 0, -100), Vec3(0, 0, 1));
    bool full = bvh.hit(r, Interval(0.001, kInfinity), rec);
    if (full) {
        double t = rec.t;
        CHECK(!bvh.hit(r, Interval(0.001, t - 0.01), rec));
        CHECK(bvh.hit(r, Interval(0.001, t + 0.01), rec));
        CHECK_NEAR(rec.t, t, 1e-12);
    }
}

TEST(bvh_handles_axis_parallel_rays_and_origins_inside_boxes) {
    std::vector<std::shared_ptr<Hittable>> objects;
    for (int i = 0; i < 8; ++i) {
        objects.push_back(std::make_shared<Sphere>(Point3(i * 3.0, 0, 0), 1, mat()));
    }
    BVH bvh(objects);
    HitRecord rec;
    CHECK(bvh.hit(Ray(Point3(-5, 0, 0), Vec3(1, 0, 0)), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.t, 4, 1e-9);
    CHECK(bvh.hit(Ray(Point3(6, 0.5, 5), Vec3(0, 0, -1)), Interval(0.001, kInfinity), rec));
    CHECK(!bvh.hit(Ray(Point3(6, 5, 5), Vec3(0, 0, -1)), Interval(0.001, kInfinity), rec));
    // Origin inside a sphere sees the far wall.
    CHECK(bvh.hit(Ray(Point3(3, 0, 0), Vec3(0, 1, 0)), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.t, 1, 1e-9);
}

TEST(bvh_structure_statistics_are_sane) {
    BVH bvh(random_spheres(1000, 3));
    const auto& s = bvh.stats();
    CHECK_EQ(s.objects, size_t(1000));
    CHECK(s.nodes >= s.leaves);
    CHECK(s.nodes <= 2 * s.objects);  // binary tree: at most 2n - 1 nodes
    CHECK_EQ(s.nodes, 2 * s.leaves - 1);
    CHECK(s.max_leaf_size <= size_t(BVH::kLeafSize) + 4);
    CHECK(s.max_depth >= 5 && s.max_depth < 40);
    CHECK(s.sah_cost > 0 && s.sah_cost < 100);

    AABB box;
    CHECK(bvh.bounding_box(box));
    CHECK(box.lo.x < -15 && box.hi.x > 15);
}

TEST(bvh_degenerate_inputs) {
    // One object, and many objects sharing the same centroid.
    BVH single(std::vector<std::shared_ptr<Hittable>>{std::make_shared<Sphere>(Point3(0, 0, 0), 1, mat())});
    HitRecord rec;
    CHECK(single.hit(Ray(Point3(0, 0, -5), Vec3(0, 0, 1)), Interval(0.001, kInfinity), rec));
    CHECK_EQ(single.stats().nodes, size_t(1));

    std::vector<std::shared_ptr<Hittable>> same;
    for (int i = 0; i < 100; ++i) same.push_back(std::make_shared<Sphere>(Point3(1, 1, 1), 0.5, mat()));
    BVH clustered(same);
    CHECK(clustered.hit(Ray(Point3(1, 1, -5), Vec3(0, 0, 1)), Interval(0.001, kInfinity), rec));
    CHECK_EQ(clustered.stats().objects, size_t(100));

    BVH empty{std::vector<std::shared_ptr<Hittable>>{}};
    CHECK(!empty.hit(Ray(Point3(0, 0, 0), Vec3(0, 0, 1)), Interval(0, kInfinity), rec));
    AABB box;
    CHECK(!empty.bounding_box(box));
}

TEST(bvh_rejects_unbounded_objects) {
    std::vector<std::shared_ptr<Hittable>> objects;
    objects.push_back(std::make_shared<Plane>(Point3(0, 0, 0), Vec3(0, 1, 0), mat()));
    bool threw = false;
    try {
        BVH bvh(objects);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(bvh_works_for_flat_axis_aligned_triangles) {
    std::vector<std::shared_ptr<Hittable>> tris;
    auto m = mat();
    for (int i = 0; i < 64; ++i) {
        double x = i % 8, z = i / 8;
        tris.push_back(std::make_shared<Triangle>(Point3(x, 0, z), Point3(x + 1, 0, z), Point3(x, 0, z + 1), m));
    }
    BVH bvh(tris);
    HitRecord rec;
    CHECK(bvh.hit(Ray(Point3(3.2, 5, 4.2), Vec3(0, -1, 0)), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.t, 5, 1e-9);
    CHECK(!bvh.hit(Ray(Point3(30, 5, 4.2), Vec3(0, -1, 0)), Interval(0.001, kInfinity), rec));
}
