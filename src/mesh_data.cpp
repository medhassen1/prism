#include "mesh_data.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace prism {

void MeshData::validate() const {
    if (!normals.empty() && normals.size() != positions.size()) {
        throw std::invalid_argument("mesh normals must match the vertex count");
    }
    if (!uvs.empty() && uvs.size() != positions.size()) {
        throw std::invalid_argument("mesh uvs must match the vertex count");
    }
    for (size_t i = 0; i < triangles.size(); ++i) {
        for (uint32_t idx : triangles[i]) {
            if (idx >= positions.size()) {
                throw std::invalid_argument("triangle " + std::to_string(i) + " references vertex " +
                                            std::to_string(idx) + " but the mesh has " +
                                            std::to_string(positions.size()));
            }
        }
    }
}

void MeshData::compute_vertex_normals() {
    normals.assign(positions.size(), Vec3(0, 0, 0));
    for (const auto& t : triangles) {
        // The cross product's length is twice the area, which weights the average by face size.
        Vec3 n = cross(positions[t[1]] - positions[t[0]], positions[t[2]] - positions[t[0]]);
        for (uint32_t idx : t) normals[idx] += n;
    }
    for (auto& n : normals) {
        n = n.near_zero(1e-300) ? Vec3(0, 1, 0) : unit(n);
    }
}

void MeshData::fit_to(double size) {
    AABB b = bounds();
    if (b.empty()) return;
    Vec3 e = b.extent();
    double longest = std::max({e.x, e.y, e.z});
    if (longest <= 0) return;
    double scale = size / longest;
    Point3 c = b.centroid();
    for (auto& p : positions) p = (p - c) * scale;
}

}  // namespace prism
