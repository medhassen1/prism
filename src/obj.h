#pragma once
#include <array>
#include <stdexcept>
#include <string>
#include <vector>

#include "mesh_data.h"

namespace prism {

/// A problem in an OBJ file; the message starts with the 1-based line number.
class ObjError : public std::runtime_error {
public:
    ObjError(int line, const std::string& message)
        : std::runtime_error("line " + std::to_string(line) + ": " + message), line_(line) {}
    int line() const { return line_; }

private:
    int line_;
};

/// One corner of a face: zero-based indices into the model's arrays, or -1 when absent.
struct ObjCorner {
    int v = -1;
    int vt = -1;
    int vn = -1;
    bool operator==(const ObjCorner& o) const { return v == o.v && vt == o.vt && vn == o.vn; }
};

struct ObjGroup {
    std::string name;
    std::vector<std::array<ObjCorner, 3>> triangles;  // faces already fan-triangulated
};

/// The raw contents of an OBJ file, before vertices are welded into a MeshData.
struct ObjModel {
    std::vector<Point3> positions;
    std::vector<Vec3> normals;
    std::vector<std::array<double, 2>> uvs;
    std::vector<ObjGroup> groups;
    std::vector<std::string> warnings;  // ignored directives and similar oddities

    size_t triangle_count() const {
        size_t n = 0;
        for (const auto& g : groups) n += g.triangles.size();
        return n;
    }
};

/// Parse Wavefront OBJ text. Supports v, vt, vn, f (all four corner forms, negative
/// indices, polygons of any size), and g/o groups. Other directives are skipped
/// with a warning.
ObjModel parse_obj(const std::string& text);
ObjModel load_obj(const std::string& path);

/// Weld corners with identical (v, vt, vn) triples into shared vertices.
/// An empty `group` selects every group; otherwise only the named one.
/// Throws std::invalid_argument if the named group does not exist.
MeshData obj_to_mesh(const ObjModel& model, const std::string& group = "");

}  // namespace prism
