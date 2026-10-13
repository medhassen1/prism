#include "obj.h"

#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <tuple>

namespace prism {

namespace {

double parse_double(const std::string& w, int line, const char* what) {
    char* end = nullptr;
    double v = std::strtod(w.c_str(), &end);
    if (end == w.c_str() || *end != '\0') {
        throw ObjError(line, std::string("expected a number for ") + what + ", got '" + w + "'");
    }
    return v;
}

/// Resolve a 1-based (or negative, relative) OBJ index against `count` entries.
int resolve_index(const std::string& token, size_t count, int line, const char* what) {
    char* end = nullptr;
    long v = std::strtol(token.c_str(), &end, 10);
    if (end == token.c_str() || *end != '\0') {
        throw ObjError(line, std::string("invalid ") + what + " index '" + token + "'");
    }
    long idx = v > 0 ? v - 1 : static_cast<long>(count) + v;  // v == 0 falls out of range below
    if (v == 0 || idx < 0 || idx >= static_cast<long>(count)) {
        throw ObjError(line, std::string(what) + " index " + token + " is out of range (have " +
                                 std::to_string(count) + ")");
    }
    return static_cast<int>(idx);
}

ObjCorner parse_corner(const std::string& word, const ObjModel& m, int line) {
    // v | v/vt | v//vn | v/vt/vn
    std::vector<std::string> parts;
    size_t start = 0;
    for (;;) {
        size_t slash = word.find('/', start);
        parts.push_back(word.substr(start, slash == std::string::npos ? std::string::npos : slash - start));
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    if (parts.size() > 3 || parts[0].empty()) {
        throw ObjError(line, "malformed face vertex '" + word + "'");
    }
    ObjCorner c;
    c.v = resolve_index(parts[0], m.positions.size(), line, "vertex");
    if (parts.size() >= 2 && !parts[1].empty()) c.vt = resolve_index(parts[1], m.uvs.size(), line, "texture");
    if (parts.size() == 3) {
        if (parts[2].empty()) throw ObjError(line, "malformed face vertex '" + word + "'");
        c.vn = resolve_index(parts[2], m.normals.size(), line, "normal");
    }
    return c;
}

}  // namespace

ObjModel parse_obj(const std::string& text) {
    ObjModel model;
    std::istringstream in(text);
    std::string raw;
    int line = 0;
    std::map<std::string, bool> warned;

    auto current_group = [&]() -> ObjGroup& {
        if (model.groups.empty()) model.groups.push_back({"default", {}});
        return model.groups.back();
    };

    while (std::getline(in, raw)) {
        ++line;
        auto hash = raw.find('#');
        if (hash != std::string::npos) raw.erase(hash);
        std::istringstream ls(raw);
        std::string cmd;
        if (!(ls >> cmd)) continue;
        std::vector<std::string> args;
        for (std::string w; ls >> w;) args.push_back(w);

        if (cmd == "v") {
            if (args.size() < 3) throw ObjError(line, "vertex needs x y z");
            model.positions.push_back({parse_double(args[0], line, "x"), parse_double(args[1], line, "y"),
                                       parse_double(args[2], line, "z")});
        } else if (cmd == "vt") {
            if (args.empty()) throw ObjError(line, "texture coordinate needs u [v]");
            double u = parse_double(args[0], line, "u");
            double v = args.size() > 1 ? parse_double(args[1], line, "v") : 0.0;
            model.uvs.push_back({u, v});
        } else if (cmd == "vn") {
            if (args.size() < 3) throw ObjError(line, "normal needs x y z");
            Vec3 n{parse_double(args[0], line, "nx"), parse_double(args[1], line, "ny"),
                   parse_double(args[2], line, "nz")};
            model.normals.push_back(n.near_zero(1e-300) ? Vec3(0, 1, 0) : unit(n));
        } else if (cmd == "f") {
            if (args.size() < 3) throw ObjError(line, "face needs at least 3 vertices");
            std::vector<ObjCorner> corners;
            for (const auto& a : args) corners.push_back(parse_corner(a, model, line));
            ObjGroup& g = current_group();
            for (size_t i = 1; i + 1 < corners.size(); ++i) {  // fan from the first corner
                g.triangles.push_back({corners[0], corners[i], corners[i + 1]});
            }
        } else if (cmd == "g" || cmd == "o") {
            std::string name = args.empty() ? "default" : args[0];
            if (!model.groups.empty() && model.groups.back().triangles.empty()) {
                model.groups.back().name = name;  // rename an empty group instead of leaving it behind
            } else {
                model.groups.push_back({name, {}});
            }
        } else if (cmd == "s" || cmd == "mtllib" || cmd == "usemtl") {
            // Smoothing groups and materials are not modelled.
        } else if (!warned[cmd]) {
            warned[cmd] = true;
            model.warnings.push_back("line " + std::to_string(line) + ": ignoring unsupported directive '" + cmd + "'");
        }
    }
    return model;
}

ObjModel load_obj(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open OBJ file '" + path + "'");
    std::stringstream ss;
    ss << f.rdbuf();
    return parse_obj(ss.str());
}

MeshData obj_to_mesh(const ObjModel& model, const std::string& group) {
    bool found = group.empty();
    for (const auto& g : model.groups) {
        if (g.name == group) found = true;
    }
    if (!found) throw std::invalid_argument("OBJ has no group named '" + group + "'");

    MeshData mesh;
    bool any_normals = false, any_uvs = false;
    std::map<std::tuple<int, int, int>, uint32_t> welded;

    auto vertex_for = [&](const ObjCorner& c) -> uint32_t {
        auto key = std::make_tuple(c.v, c.vt, c.vn);
        auto it = welded.find(key);
        if (it != welded.end()) return it->second;
        uint32_t index = static_cast<uint32_t>(mesh.positions.size());
        mesh.positions.push_back(model.positions[c.v]);
        mesh.uvs.push_back(c.vt >= 0 ? model.uvs[c.vt] : std::array<double, 2>{0, 0});
        mesh.normals.push_back(c.vn >= 0 ? model.normals[c.vn] : Vec3(0, 0, 0));
        any_uvs = any_uvs || c.vt >= 0;
        any_normals = any_normals || c.vn >= 0;
        welded.emplace(key, index);
        return index;
    };

    for (const auto& g : model.groups) {
        if (!group.empty() && g.name != group) continue;
        for (const auto& t : g.triangles) {
            mesh.triangles.push_back({vertex_for(t[0]), vertex_for(t[1]), vertex_for(t[2])});
        }
    }

    if (!any_uvs) mesh.uvs.clear();
    if (!any_normals) {
        mesh.normals.clear();
    } else {
        // Mixed files: corners without a normal get a computed one so the array stays dense.
        MeshData reference = mesh;
        reference.compute_vertex_normals();
        for (size_t i = 0; i < mesh.normals.size(); ++i) {
            if (mesh.normals[i].near_zero(1e-300)) mesh.normals[i] = reference.normals[i];
        }
    }
    return mesh;
}

}  // namespace prism
