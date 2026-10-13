#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "aabb.h"
#include "vec3.h"

namespace prism {

/// Indexed triangle soup shared by every triangle of a mesh.
///
/// Vertices carry an optional normal and UV; `normals` and `uvs` are either
/// empty or exactly as long as `positions`.
struct MeshData {
    std::vector<Point3> positions;
    std::vector<Vec3> normals;
    std::vector<std::array<double, 2>> uvs;
    std::vector<std::array<uint32_t, 3>> triangles;

    size_t vertex_count() const { return positions.size(); }
    size_t triangle_count() const { return triangles.size(); }
    bool has_normals() const { return !normals.empty(); }
    bool has_uvs() const { return !uvs.empty(); }

    AABB bounds() const {
        AABB b;
        for (const auto& p : positions) b.expand(p);
        return b;
    }

    /// Throws std::invalid_argument if an index or attribute array is inconsistent.
    void validate() const;

    /// Replace `normals` with area-weighted averages of the adjacent face normals.
    void compute_vertex_normals();

    /// Translate and uniformly scale so the bounding box is centred at the origin
    /// and its longest side equals `size`. Does nothing for an empty mesh.
    void fit_to(double size);
};

}  // namespace prism
