#include "mesh_gen.h"

#include <cmath>
#include <map>
#include <stdexcept>
#include <utility>

#include "interval.h"

namespace prism {

void orient_to_normals(MeshData& mesh) {
    if (!mesh.has_normals()) return;
    for (auto& t : mesh.triangles) {
        Vec3 geometric = cross(mesh.positions[t[1]] - mesh.positions[t[0]], mesh.positions[t[2]] - mesh.positions[t[0]]);
        Vec3 shading = mesh.normals[t[0]] + mesh.normals[t[1]] + mesh.normals[t[2]];
        if (dot(geometric, shading) < 0) std::swap(t[1], t[2]);
    }
}

namespace {

void assign_sphere_uvs(MeshData& m) {
    m.uvs.resize(m.positions.size());
    for (size_t i = 0; i < m.positions.size(); ++i) {
        const Point3& p = m.positions[i];
        m.uvs[i] = {std::atan2(p.z, p.x) / (2 * kPi) + 0.5, std::acos(std::fmax(-1.0, std::fmin(1.0, p.y))) / kPi};
    }
}

/// Faces that straddle the u = 0/1 seam would interpolate across the whole texture.
/// Give those faces private copies of the low-u vertices shifted to u + 1.
void fix_uv_seam(MeshData& m) {
    std::map<uint32_t, uint32_t> shifted;
    for (auto& t : m.triangles) {
        double lo = 2, hi = -1;
        for (uint32_t idx : t) {
            lo = std::fmin(lo, m.uvs[idx][0]);
            hi = std::fmax(hi, m.uvs[idx][0]);
        }
        if (hi - lo <= 0.5) continue;
        for (uint32_t& idx : t) {
            if (m.uvs[idx][0] >= 0.5) continue;
            auto it = shifted.find(idx);
            if (it == shifted.end()) {
                uint32_t copy = static_cast<uint32_t>(m.positions.size());
                m.positions.push_back(m.positions[idx]);
                m.normals.push_back(m.normals[idx]);
                m.uvs.push_back({m.uvs[idx][0] + 1.0, m.uvs[idx][1]});
                it = shifted.emplace(idx, copy).first;
            }
            idx = it->second;
        }
    }
}

}  // namespace

MeshData make_icosphere(int subdivisions) {
    if (subdivisions < 0 || subdivisions > 7) {
        throw std::invalid_argument("icosphere subdivisions must be between 0 and 7");
    }
    MeshData m;
    const double t = (1.0 + std::sqrt(5.0)) / 2.0;
    const Point3 base[12] = {{-1, t, 0}, {1, t, 0},  {-1, -t, 0}, {1, -t, 0}, {0, -1, t}, {0, 1, t},
                             {0, -1, -t}, {0, 1, -t}, {t, 0, -1},  {t, 0, 1},  {-t, 0, -1}, {-t, 0, 1}};
    for (const auto& p : base) m.positions.push_back(unit(p));
    m.triangles = {{0, 11, 5}, {0, 5, 1},  {0, 1, 7},   {0, 7, 10}, {0, 10, 11}, {1, 5, 9},  {5, 11, 4},
                   {11, 10, 2}, {10, 7, 6}, {7, 1, 8},   {3, 9, 4},  {3, 4, 2},   {3, 2, 6},  {3, 6, 8},
                   {3, 8, 9},  {4, 9, 5},  {2, 4, 11},  {6, 2, 10}, {8, 6, 7},   {9, 8, 1}};

    for (int level = 0; level < subdivisions; ++level) {
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> midpoints;
        auto midpoint = [&](uint32_t a, uint32_t b) {
            auto key = a < b ? std::make_pair(a, b) : std::make_pair(b, a);
            auto it = midpoints.find(key);
            if (it != midpoints.end()) return it->second;
            uint32_t idx = static_cast<uint32_t>(m.positions.size());
            m.positions.push_back(unit(m.positions[a] + m.positions[b]));
            midpoints.emplace(key, idx);
            return idx;
        };
        std::vector<std::array<uint32_t, 3>> next;
        next.reserve(m.triangles.size() * 4);
        for (const auto& tri : m.triangles) {
            uint32_t ab = midpoint(tri[0], tri[1]);
            uint32_t bc = midpoint(tri[1], tri[2]);
            uint32_t ca = midpoint(tri[2], tri[0]);
            next.push_back({tri[0], ab, ca});
            next.push_back({tri[1], bc, ab});
            next.push_back({tri[2], ca, bc});
            next.push_back({ab, bc, ca});
        }
        m.triangles = std::move(next);
    }

    m.normals = m.positions;  // unit sphere: the normal is the position
    orient_to_normals(m);
    assign_sphere_uvs(m);
    fix_uv_seam(m);
    return m;
}

MeshData make_torus(double major, double minor, int major_segments, int minor_segments) {
    if (major <= 0 || minor <= 0) throw std::invalid_argument("torus radii must be positive");
    if (major_segments < 3 || minor_segments < 3) throw std::invalid_argument("torus needs at least 3 segments each way");
    MeshData m;
    const int cols = major_segments + 1, rows = minor_segments + 1;  // duplicate the seam for clean UVs
    for (int i = 0; i < cols; ++i) {
        double theta = 2 * kPi * i / major_segments;
        for (int j = 0; j < rows; ++j) {
            double phi = 2 * kPi * j / minor_segments;
            double ring = major + minor * std::cos(phi);
            m.positions.push_back({ring * std::cos(theta), minor * std::sin(phi), ring * std::sin(theta)});
            m.normals.push_back({std::cos(phi) * std::cos(theta), std::sin(phi), std::cos(phi) * std::sin(theta)});
            m.uvs.push_back({static_cast<double>(i) / major_segments, static_cast<double>(j) / minor_segments});
        }
    }
    for (int i = 0; i < major_segments; ++i) {
        for (int j = 0; j < minor_segments; ++j) {
            uint32_t a = i * rows + j, b = (i + 1) * rows + j, c = (i + 1) * rows + j + 1, d = i * rows + j + 1;
            m.triangles.push_back({a, b, c});
            m.triangles.push_back({a, c, d});
        }
    }
    orient_to_normals(m);
    return m;
}

MeshData make_grid(int cells, double size, double wave_amplitude, double wave_frequency) {
    if (cells < 1) throw std::invalid_argument("grid needs at least one cell");
    if (size <= 0) throw std::invalid_argument("grid size must be positive");
    MeshData m;
    const int stride = cells + 1;
    for (int j = 0; j <= cells; ++j) {
        for (int i = 0; i <= cells; ++i) {
            double fx = static_cast<double>(i) / cells, fz = static_cast<double>(j) / cells;
            double x = (fx - 0.5) * size, z = (fz - 0.5) * size;
            double y = wave_amplitude * std::sin(wave_frequency * x) * std::cos(wave_frequency * z);
            m.positions.push_back({x, y, z});
            m.uvs.push_back({fx, fz});
        }
    }
    for (int j = 0; j < cells; ++j) {
        for (int i = 0; i < cells; ++i) {
            uint32_t a = j * stride + i, b = a + 1, d = a + stride, c = d + 1;
            m.triangles.push_back({a, c, b});  // counter-clockwise seen from +Y
            m.triangles.push_back({a, d, c});
        }
    }
    m.compute_vertex_normals();
    return m;
}

}  // namespace prism
