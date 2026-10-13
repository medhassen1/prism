#include <stdexcept>

#include "harness.h"
#include "mesh.h"

using namespace prism;

namespace {

std::shared_ptr<Material> mat() { return std::make_shared<Lambertian>(Color(0.5, 0.5, 0.5)); }

std::shared_ptr<MeshData> floor_quad() {
    auto m = std::make_shared<MeshData>();
    m->positions = {{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}};
    m->triangles = {{0, 2, 1}, {0, 3, 2}};
    return m;
}

}  // namespace

TEST(mesh_hit_finds_the_nearest_triangle_and_sets_geometric_normal) {
    Mesh mesh(floor_quad(), mat(), false);
    HitRecord rec;
    CHECK(mesh.hit(Ray(Point3(0.2, 3, 0.3), Vec3(0, -1, 0)), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.t, 3, 1e-12);
    CHECK(rec.front_face);
    CHECK_NEAR(rec.normal.y, 1, 1e-12);
    CHECK(rec.material != nullptr);
    // From below the hit is a back face and the normal flips against the ray.
    CHECK(mesh.hit(Ray(Point3(0.2, -3, 0.3), Vec3(0, 1, 0)), Interval(0.001, kInfinity), rec));
    CHECK(!rec.front_face);
    CHECK_NEAR(rec.normal.y, -1, 1e-12);
    CHECK(!mesh.hit(Ray(Point3(5, 3, 0), Vec3(0, -1, 0)), Interval(0.001, kInfinity), rec));
}

TEST(mesh_smooth_shading_interpolates_normals) {
    auto data = floor_quad();
    // Tilt the corner normals outward so the centre of an edge picks up a slant.
    data->normals = {unit(Vec3(-1, 4, -1)), unit(Vec3(1, 4, -1)), unit(Vec3(1, 4, 1)), unit(Vec3(-1, 4, 1))};
    Mesh smooth(data, mat(), true);
    Mesh flat(data, mat(), false);
    CHECK(smooth.smooth());
    CHECK(!flat.smooth());

    HitRecord a, b;
    Ray r(Point3(0.8, 2, 0.2), Vec3(0, -1, 0));
    CHECK(smooth.hit(r, Interval(0.001, kInfinity), a));
    CHECK(flat.hit(r, Interval(0.001, kInfinity), b));
    CHECK_NEAR(b.normal.x, 0, 1e-12);
    CHECK(a.normal.x > 0.05);  // leans toward +x near the x = 1 edge
    CHECK_NEAR(a.normal.length(), 1, 1e-12);
    CHECK(a.normal.y > 0.8);
}

TEST(mesh_smooth_flag_is_ignored_without_normals) {
    Mesh mesh(floor_quad(), mat(), true);
    CHECK(!mesh.smooth());
}

TEST(mesh_interpolates_uvs) {
    auto data = floor_quad();
    data->uvs = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    Mesh mesh(data, mat(), false);
    HitRecord rec;
    CHECK(mesh.hit(Ray(Point3(0.5, 1, -0.5), Vec3(0, -1, 0)), Interval(0.001, kInfinity), rec));
    CHECK_NEAR(rec.u, 0.75, 1e-12);
    CHECK_NEAR(rec.v, 0.25, 1e-12);
}

TEST(mesh_bounds_and_stats) {
    Mesh mesh(floor_quad(), mat(), false);
    AABB b;
    CHECK(mesh.bounding_box(b));
    CHECK(b.lo.x <= -1 && b.hi.x >= 1);
    CHECK_NEAR(b.hi.y - b.lo.y, 0, 1e-6);
    CHECK_EQ(mesh.bvh_stats().objects, size_t(2));
    CHECK_EQ(mesh.data().triangle_count(), size_t(2));
}

TEST(mesh_rejects_inconsistent_data) {
    auto data = floor_quad();
    data->triangles.push_back({0, 1, 77});
    bool threw = false;
    try {
        Mesh mesh(data, mat(), false);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(mesh_with_no_triangles_never_hits) {
    auto data = std::make_shared<MeshData>();
    Mesh mesh(data, mat(), false);
    HitRecord rec;
    CHECK(!mesh.hit(Ray(Point3(0, 0, 0), Vec3(0, 0, 1)), Interval(0, kInfinity), rec));
    AABB b;
    CHECK(!mesh.bounding_box(b));
}
