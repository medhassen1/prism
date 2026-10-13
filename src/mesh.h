#pragma once
#include <memory>

#include "bvh.h"
#include "hittable.h"
#include "material.h"
#include "mesh_data.h"

namespace prism {

/// A triangle mesh with its own BVH.
///
/// Because the acceleration structure lives inside the mesh, a single Mesh can
/// be placed many times through Instance without rebuilding anything. When
/// `smooth` is set and the data has vertex normals, shading normals are
/// interpolated across each face; the geometric normal still decides which
/// side of the surface the ray hit.
class Mesh : public Hittable {
public:
    Mesh(std::shared_ptr<const MeshData> data, std::shared_ptr<Material> material, bool smooth = true);

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override;
    bool bounding_box(AABB& box) const override;

    const MeshData& data() const { return *data_; }
    const BVH::Stats& bvh_stats() const { return bvh_->stats(); }
    bool smooth() const { return smooth_; }

private:
    std::shared_ptr<const MeshData> data_;
    std::shared_ptr<Material> material_;
    bool smooth_;
    std::unique_ptr<BVH> bvh_;
};

}  // namespace prism
