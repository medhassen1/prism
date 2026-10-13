#include <stdexcept>

#include "harness.h"
#include "mesh_data.h"

using namespace prism;

static MeshData quad() {
    MeshData m;
    m.positions = {{0, 0, 0}, {2, 0, 0}, {2, 0, 2}, {0, 0, 2}};
    m.triangles = {{0, 2, 1}, {0, 3, 2}};
    return m;
}

TEST(mesh_data_counts_and_bounds) {
    MeshData m = quad();
    CHECK_EQ(m.vertex_count(), size_t(4));
    CHECK_EQ(m.triangle_count(), size_t(2));
    CHECK(!m.has_normals());
    CHECK(!m.has_uvs());
    AABB b = m.bounds();
    CHECK(b.lo == Point3(0, 0, 0));
    CHECK(b.hi == Point3(2, 0, 2));
    m.validate();
}

TEST(mesh_data_validate_rejects_bad_indices_and_attribute_sizes) {
    MeshData m = quad();
    m.triangles.push_back({0, 1, 9});
    bool threw = false;
    try {
        m.validate();
    } catch (const std::invalid_argument& e) {
        threw = std::string(e.what()).find("vertex 9") != std::string::npos;
    }
    CHECK(threw);

    MeshData n = quad();
    n.normals = {{0, 1, 0}};
    threw = false;
    try {
        n.validate();
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    MeshData u = quad();
    u.uvs = {{0, 0}, {1, 0}};
    threw = false;
    try {
        u.validate();
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(mesh_data_vertex_normals_follow_winding) {
    MeshData m = quad();
    m.compute_vertex_normals();
    CHECK_EQ(m.normals.size(), size_t(4));
    // Winding (0,2,1) gives a cross product along +y.
    for (const auto& n : m.normals) {
        CHECK_NEAR(n.y, 1, 1e-12);
        CHECK_NEAR(n.length(), 1, 1e-12);
    }
    m.triangles = {{0, 1, 2}, {0, 2, 3}};  // reversed winding flips the normals
    m.compute_vertex_normals();
    CHECK_NEAR(m.normals[0].y, -1, 1e-12);
}

TEST(mesh_data_vertex_normals_average_adjacent_faces) {
    // A square pyramid: the apex normal is the symmetric average, pointing straight up,
    // and each base corner leans outward.
    MeshData m;
    m.positions = {{0, 1, 0}, {1, 0, 1}, {1, 0, -1}, {-1, 0, -1}, {-1, 0, 1}};
    m.triangles = {{0, 1, 2}, {0, 2, 3}, {0, 3, 4}, {0, 4, 1}};
    m.compute_vertex_normals();
    CHECK_NEAR(m.normals[0].x, 0, 1e-12);
    CHECK_NEAR(m.normals[0].y, 1, 1e-12);
    CHECK_NEAR(m.normals[0].z, 0, 1e-12);
    CHECK(m.normals[1].x > 0 && m.normals[1].z > 0 && m.normals[1].y > 0);
    CHECK(m.normals[3].x < 0 && m.normals[3].z < 0);
}

TEST(mesh_data_unreferenced_vertices_get_a_default_normal) {
    MeshData m = quad();
    m.positions.push_back({9, 9, 9});
    m.compute_vertex_normals();
    CHECK(m.normals[4] == Vec3(0, 1, 0));
}

TEST(mesh_data_fit_centres_and_scales) {
    MeshData m = quad();
    m.fit_to(10);
    AABB b = m.bounds();
    CHECK_NEAR(b.centroid().x, 0, 1e-12);
    CHECK_NEAR(b.centroid().z, 0, 1e-12);
    CHECK_NEAR(b.extent().x, 10, 1e-12);
    MeshData empty;
    empty.fit_to(5);  // must not crash or divide by zero
    CHECK_EQ(empty.vertex_count(), size_t(0));
}
