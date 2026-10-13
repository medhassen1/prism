#include <cmath>
#include <map>
#include <stdexcept>
#include <tuple>

#include "harness.h"
#include "mesh_gen.h"

using namespace prism;

namespace {

double signed_volume(const MeshData& m) {
    double v = 0;
    for (const auto& t : m.triangles) {
        v += dot(m.positions[t[0]], cross(m.positions[t[1]], m.positions[t[2]])) / 6.0;
    }
    return v;
}

double surface_area(const MeshData& m) {
    double a = 0;
    for (const auto& t : m.triangles) {
        a += 0.5 * cross(m.positions[t[1]] - m.positions[t[0]], m.positions[t[2]] - m.positions[t[0]]).length();
    }
    return a;
}

using Key = std::tuple<long long, long long, long long>;

Key quantise(const Point3& p) {
    auto q = [](double x) { return static_cast<long long>(std::llround(x * 1e6)); };
    return {q(p.x), q(p.y), q(p.z)};
}

/// True when every edge, after welding vertices that share a position, is used by exactly two faces.
bool is_closed_manifold(const MeshData& m) {
    std::map<std::pair<Key, Key>, int> edges;
    for (const auto& t : m.triangles) {
        for (int e = 0; e < 3; ++e) {
            Key a = quantise(m.positions[t[e]]), b = quantise(m.positions[t[(e + 1) % 3]]);
            ++edges[a < b ? std::make_pair(a, b) : std::make_pair(b, a)];
        }
    }
    for (const auto& kv : edges) {
        if (kv.second != 2) return false;
    }
    return true;
}

template <typename F>
bool throws(F f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

}  // namespace

TEST(icosphere_triangle_counts_grow_by_four) {
    for (int level = 0; level <= 4; ++level) {
        MeshData m = make_icosphere(level);
        CHECK_EQ(m.triangle_count(), size_t(20) << (2 * level));
        m.validate();
    }
    CHECK_EQ(make_icosphere(0).vertex_count() >= 12, true);
}

TEST(icosphere_is_a_closed_outward_facing_unit_sphere) {
    MeshData m = make_icosphere(3);
    CHECK(is_closed_manifold(m));
    for (const auto& p : m.positions) CHECK_NEAR(p.length(), 1, 1e-12);
    for (size_t i = 0; i < m.positions.size(); ++i) {
        CHECK_NEAR(dot(m.normals[i], m.positions[i]), 1, 1e-12);
    }
    CHECK(signed_volume(m) > 0);  // positive volume means outward winding
    CHECK_NEAR(signed_volume(m), 4.0 / 3.0 * kPi, 0.05);
    CHECK_NEAR(surface_area(m), 4 * kPi, 0.1);
}

TEST(icosphere_uvs_do_not_wrap_inside_a_face) {
    MeshData m = make_icosphere(3);
    CHECK(m.has_uvs());
    CHECK_EQ(m.uvs.size(), m.positions.size());
    // Only faces that contain a pole may span a wide u range; that is inherent to
    // a longitude/latitude mapping, and those faces sit at the extreme v values.
    int polar_wide = 0;
    for (const auto& t : m.triangles) {
        double lo = 9, hi = -9, vmin = 9, vmax = -9;
        for (uint32_t idx : t) {
            lo = std::fmin(lo, m.uvs[idx][0]);
            hi = std::fmax(hi, m.uvs[idx][0]);
            vmin = std::fmin(vmin, m.uvs[idx][1]);
            vmax = std::fmax(vmax, m.uvs[idx][1]);
        }
        if (hi - lo >= 0.5) {
            ++polar_wide;
            CHECK(vmin < 0.05 || vmax > 0.95);
        }
    }
    CHECK(polar_wide <= 4);
    // Duplicated seam vertices push u past 1.
    double max_u = 0;
    for (const auto& uv : m.uvs) max_u = std::fmax(max_u, uv[0]);
    CHECK(max_u > 1.0);
}

TEST(icosphere_rejects_out_of_range_levels) {
    CHECK(throws([] { make_icosphere(-1); }));
    CHECK(throws([] { make_icosphere(8); }));
}

TEST(torus_has_the_analytic_area_and_volume) {
    const double R = 2, r = 0.5;
    MeshData m = make_torus(R, r, 96, 48);
    CHECK_EQ(m.triangle_count(), size_t(2 * 96 * 48));
    CHECK(is_closed_manifold(m));
    CHECK_NEAR(surface_area(m), 4 * kPi * kPi * R * r, 0.15);
    CHECK_NEAR(signed_volume(m), 2 * kPi * kPi * R * r * r, 0.05);
    for (size_t i = 0; i < m.normals.size(); ++i) CHECK_NEAR(m.normals[i].length(), 1, 1e-12);
    AABB b = m.bounds();
    CHECK_NEAR(b.hi.x, R + r, 1e-6);
    CHECK_NEAR(b.hi.y, r, 1e-6);
}

TEST(torus_rejects_bad_parameters) {
    CHECK(throws([] { make_torus(0, 1, 8, 8); }));
    CHECK(throws([] { make_torus(1, -1, 8, 8); }));
    CHECK(throws([] { make_torus(1, 0.3, 2, 8); }));
    CHECK(throws([] { make_torus(1, 0.3, 8, 2); }));
}

TEST(flat_grid_faces_up_and_covers_the_requested_area) {
    MeshData m = make_grid(10, 4);
    CHECK_EQ(m.vertex_count(), size_t(121));
    CHECK_EQ(m.triangle_count(), size_t(200));
    CHECK_NEAR(surface_area(m), 16, 1e-9);
    for (const auto& n : m.normals) CHECK_NEAR(n.y, 1, 1e-12);
    for (const auto& t : m.triangles) {
        Vec3 g = cross(m.positions[t[1]] - m.positions[t[0]], m.positions[t[2]] - m.positions[t[0]]);
        CHECK(g.y > 0);
    }
    AABB b = m.bounds();
    CHECK_NEAR(b.lo.x, -2, 1e-12);
    CHECK_NEAR(b.hi.z, 2, 1e-12);
    CHECK_NEAR(m.uvs[0][0], 0, 1e-12);
    CHECK_NEAR(m.uvs.back()[1], 1, 1e-12);
}

TEST(wavy_grid_displaces_heights_and_tilts_normals) {
    MeshData m = make_grid(40, 6, 0.5, 2.0);
    AABB b = m.bounds();
    CHECK(b.hi.y > 0.3 && b.hi.y <= 0.5 + 1e-9);
    CHECK(b.lo.y < -0.3);
    double min_ny = 1;
    for (const auto& n : m.normals) min_ny = std::fmin(min_ny, n.y);
    CHECK(min_ny < 0.95);
    for (const auto& n : m.normals) CHECK(n.y > 0);
}

TEST(grid_rejects_bad_parameters) {
    CHECK(throws([] { make_grid(0, 1); }));
    CHECK(throws([] { make_grid(4, 0); }));
}

TEST(orient_to_normals_flips_inverted_triangles) {
    MeshData m = make_grid(2, 2);
    for (auto& t : m.triangles) std::swap(t[1], t[2]);
    orient_to_normals(m);
    for (const auto& t : m.triangles) {
        Vec3 g = cross(m.positions[t[1]] - m.positions[t[0]], m.positions[t[2]] - m.positions[t[0]]);
        CHECK(g.y > 0);
    }
    MeshData no_normals;
    no_normals.positions = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    no_normals.triangles = {{0, 1, 2}};
    orient_to_normals(no_normals);  // nothing to orient against; must be a no-op
    CHECK_EQ(no_normals.triangles[0][1], uint32_t(1));
}
