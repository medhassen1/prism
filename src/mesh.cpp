#include "mesh.h"

#include <cmath>

namespace prism {

namespace {

/// One triangle of a mesh. It only stores an index; vertex data stays in MeshData.
class MeshTriangle : public Hittable {
public:
    MeshTriangle(const MeshData* data, uint32_t index, const Material* material, bool smooth)
        : data_(data), index_(index), material_(material), smooth_(smooth) {}

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        const auto& tri = data_->triangles[index_];
        const Point3& p0 = data_->positions[tri[0]];
        const Vec3 e1 = data_->positions[tri[1]] - p0;
        const Vec3 e2 = data_->positions[tri[2]] - p0;

        // Moller-Trumbore.
        const Vec3 p = cross(r.direction, e2);
        const double det = dot(e1, p);
        if (std::fabs(det) < 1e-14) return false;
        const double inv = 1.0 / det;
        const Vec3 s = r.origin - p0;
        const double u = dot(s, p) * inv;
        if (u < 0 || u > 1) return false;
        const Vec3 q = cross(s, e1);
        const double v = dot(r.direction, q) * inv;
        if (v < 0 || u + v > 1) return false;
        const double t = dot(e2, q) * inv;
        if (!t_range.surrounds(t)) return false;

        const double w0 = 1 - u - v;
        rec.t = t;
        rec.p = r.at(t);
        rec.material = material_;

        const Vec3 geometric = unit(cross(e1, e2));
        rec.front_face = dot(r.direction, geometric) < 0;

        Vec3 shading = geometric;
        if (smooth_) {
            const Vec3 n = w0 * data_->normals[tri[0]] + u * data_->normals[tri[1]] + v * data_->normals[tri[2]];
            if (!n.near_zero(1e-12)) {
                shading = unit(n);
                // Keep the interpolated normal on the same side as the geometric one.
                if (dot(shading, geometric) < 0) shading = -shading;
            }
        }
        rec.normal = rec.front_face ? shading : -shading;

        if (data_->has_uvs()) {
            const auto& a = data_->uvs[tri[0]];
            const auto& b = data_->uvs[tri[1]];
            const auto& c = data_->uvs[tri[2]];
            rec.u = w0 * a[0] + u * b[0] + v * c[0];
            rec.v = w0 * a[1] + u * b[1] + v * c[1];
        } else {
            rec.u = u;
            rec.v = v;
        }
        return true;
    }

    bool bounding_box(AABB& box) const override {
        const auto& tri = data_->triangles[index_];
        AABB b;
        for (uint32_t idx : tri) b.expand(data_->positions[idx]);
        box = b.padded(1e-9 + 1e-9 * std::fabs(b.hi.x - b.lo.x));
        return true;
    }

private:
    const MeshData* data_;
    uint32_t index_;
    const Material* material_;
    bool smooth_;
};

}  // namespace

Mesh::Mesh(std::shared_ptr<const MeshData> data, std::shared_ptr<Material> material, bool smooth)
    : data_(std::move(data)), material_(std::move(material)), smooth_(smooth && data_->has_normals()) {
    data_->validate();
    std::vector<std::shared_ptr<Hittable>> tris;
    tris.reserve(data_->triangle_count());
    triangles_.reserve(data_->triangle_count());
    for (uint32_t i = 0; i < data_->triangle_count(); ++i) {
        tris.push_back(std::make_shared<MeshTriangle>(data_.get(), i, material_.get(), smooth_));
        triangles_.push_back(tris.back().get());
    }
    bvh_ = std::make_unique<BVH>(std::move(tris));
}

bool Mesh::hit(const Ray& r, Interval t_range, HitRecord& rec) const {
    if (use_bvh_) return bvh_->hit(r, t_range, rec);
    HitRecord tmp;
    bool any = false;
    double closest = t_range.max;
    for (const Hittable* tri : triangles_) {
        if (tri->hit(r, Interval(t_range.min, closest), tmp)) {
            any = true;
            closest = tmp.t;
            rec = tmp;
        }
    }
    return any;
}

bool Mesh::bounding_box(AABB& box) const {
    return bvh_->bounding_box(box);
}

}  // namespace prism
