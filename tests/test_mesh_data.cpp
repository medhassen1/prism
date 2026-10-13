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
    // Winding (0,2,1) is clockwise seen from +y, so the normal points down.
    for (const auto& n : m.normals) {
        CHECK_NEAR(n.y, -1, 1e-12);
        CHECK_NEAR(n.length(), 1, 1e-12);
    }
}

TEST(mesh_data_vertex_normals_average_adjacent_faces) {
    // A tent: two faces meeting at a ridge; the ridge vertices get the mean normal.
    MeshData m;
    m.positions = {{-1, 0, 0}, {0, 1, 0}, {1, 0, 0}, {-1, 0, 1}, {0, 1, 1}, {1, 0, 1}};
    m.triangles = {{0, 3, 1}, {1, 3, 4}, {1, 4, 2}, {2, 4, 5}};
    m.compute_vertex_normals();
    CHECK_NEAR(m.normals[1].x, 0, 1e-9);  // ridge normal is vertical
    CHECK_NEAR(m.normals[1].y, 1, 1e-9);
    CHECK(m.normals[0].x < 0);
    CHECK(m.normals[2].x > 0);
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
