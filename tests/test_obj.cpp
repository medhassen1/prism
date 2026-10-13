#include <stdexcept>
#include <string>

#include "harness.h"
#include "obj.h"

using namespace prism;

namespace {

const char* kCube =
    "# unit cube made of quads\n"
    "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n"
    "v 0 0 1\nv 1 0 1\nv 1 1 1\nv 0 1 1\n"
    "f 1 4 3 2\nf 5 6 7 8\nf 1 2 6 5\nf 2 3 7 6\nf 3 4 8 7\nf 4 1 5 8\n";

std::string error_of(const std::string& text) {
    try {
        parse_obj(text);
    } catch (const ObjError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST(obj_parses_quads_into_triangles) {
    ObjModel m = parse_obj(kCube);
    CHECK_EQ(m.positions.size(), size_t(8));
    CHECK_EQ(m.groups.size(), size_t(1));
    CHECK_EQ(m.triangle_count(), size_t(12));
    CHECK(m.warnings.empty());
    MeshData mesh = obj_to_mesh(m);
    CHECK_EQ(mesh.vertex_count(), size_t(8));  // welded: corners share vertices
    CHECK_EQ(mesh.triangle_count(), size_t(12));
    CHECK(!mesh.has_normals());
    CHECK(!mesh.has_uvs());
    mesh.validate();
}

TEST(obj_polygons_are_fanned_from_the_first_corner) {
    ObjModel m = parse_obj("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv -1 0.5 0\nf 1 2 3 4 5\n");
    CHECK_EQ(m.triangle_count(), size_t(3));
    const auto& t = m.groups[0].triangles;
    CHECK_EQ(t[0][0].v, 0);
    CHECK_EQ(t[0][1].v, 1);
    CHECK_EQ(t[0][2].v, 2);
    CHECK_EQ(t[2][1].v, 3);
    CHECK_EQ(t[2][2].v, 4);
}

TEST(obj_supports_all_corner_forms) {
    ObjModel m = parse_obj(
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nvn 0 0 2\n"
        "f 1 2 3\nf 1/1 2/2 3/3\nf 1//1 2//1 3//1\nf 1/1/1 2/2/1 3/3/1\n");
    const auto& tris = m.groups[0].triangles;
    CHECK_EQ(tris.size(), size_t(4));
    CHECK_EQ(tris[0][0].vt, -1);
    CHECK_EQ(tris[0][0].vn, -1);
    CHECK_EQ(tris[1][1].vt, 1);
    CHECK_EQ(tris[1][1].vn, -1);
    CHECK_EQ(tris[2][2].vn, 0);
    CHECK_EQ(tris[2][2].vt, -1);
    CHECK_EQ(tris[3][2].vt, 2);
    CHECK_EQ(tris[3][2].vn, 0);
    CHECK_NEAR(m.normals[0].z, 1, 1e-12);  // normals are normalised on load
}

TEST(obj_negative_indices_count_back_from_the_latest_element) {
    ObjModel m = parse_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf -3 -2 -1\nv 5 5 5\nf -1 -2 -3\n");
    const auto& t = m.groups[0].triangles;
    CHECK_EQ(t[0][0].v, 0);
    CHECK_EQ(t[0][2].v, 2);
    CHECK_EQ(t[1][0].v, 3);  // relative to the four vertices defined by then
    CHECK_EQ(t[1][2].v, 1);
}

TEST(obj_groups_split_and_select) {
    ObjModel m = parse_obj(
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nv 1 1 0\n"
        "g first\nf 1 2 3\ng second\nf 2 4 3\nf 1 2 4\n");
    CHECK_EQ(m.groups.size(), size_t(2));
    CHECK(m.groups[0].name == "first");
    CHECK_EQ(m.groups[1].triangles.size(), size_t(2));
    CHECK_EQ(obj_to_mesh(m).triangle_count(), size_t(3));
    CHECK_EQ(obj_to_mesh(m, "second").triangle_count(), size_t(2));
    CHECK_EQ(obj_to_mesh(m, "second").vertex_count(), size_t(4));
    bool threw = false;
    try {
        obj_to_mesh(m, "third");
    } catch (const std::invalid_argument& e) {
        threw = std::string(e.what()).find("third") != std::string::npos;
    }
    CHECK(threw);
}

TEST(obj_object_directive_names_a_group_and_empty_groups_are_reused) {
    ObjModel m = parse_obj("g a\ng b\no c\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    CHECK_EQ(m.groups.size(), size_t(1));
    CHECK(m.groups[0].name == "c");
}

TEST(obj_vertices_are_welded_only_when_all_attributes_match) {
    ObjModel m = parse_obj(
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nv 1 1 0\nvn 0 0 1\nvn 0 1 0\n"
        "f 1//1 2//1 3//1\nf 2//2 4//2 3//2\n");
    MeshData mesh = obj_to_mesh(m);
    CHECK_EQ(mesh.vertex_count(), size_t(6));  // vertices 2 and 3 appear with two different normals
    CHECK(mesh.has_normals());
    CHECK_EQ(mesh.normals.size(), size_t(6));
}

TEST(obj_mixed_normals_are_completed_with_computed_ones) {
    ObjModel m = parse_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nv 1 1 0\nvn 0 0 1\nf 1//1 2//1 3//1\nf 2 4 3\n");
    MeshData mesh = obj_to_mesh(m);
    CHECK(mesh.has_normals());
    for (const auto& n : mesh.normals) CHECK_NEAR(n.length(), 1, 1e-9);
}

TEST(obj_ignores_comments_blank_lines_and_known_noise) {
    ObjModel m = parse_obj(
        "# header\n\nmtllib thing.mtl\nusemtl red\ns off\nv 0 0 0 # inline\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    CHECK(m.warnings.empty());
    CHECK_EQ(m.triangle_count(), size_t(1));
}

TEST(obj_warns_about_unsupported_directives_once) {
    ObjModel m = parse_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nl 1 2\nl 2 3\nf 1 2 3\ncurv 0 1 1 2\n");
    CHECK_EQ(m.warnings.size(), size_t(2));
    CHECK(m.warnings[0].find("'l'") != std::string::npos);
    CHECK(m.warnings[0].find("line 4") != std::string::npos);
}

TEST(obj_error_messages_carry_line_numbers) {
    CHECK(error_of("v 0 0\n").find("line 1: vertex needs x y z") == 0);
    CHECK(error_of("v 0 0 0\nv 1 abc 0\n").find("line 2: expected a number for y, got 'abc'") == 0);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nf 1 2\n").find("line 3: face needs at least 3 vertices") == 0);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 4\n").find("line 4: vertex index 4 is out of range") == 0);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 0\n").find("out of range") != std::string::npos);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 -4\n").find("out of range") != std::string::npos);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1/1 2 3\n").find("texture index 1 is out of range") != std::string::npos);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1//1 2 3\n").find("normal index 1 is out of range") != std::string::npos);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1/2/3/4 2 3\n").find("malformed face vertex") != std::string::npos);
    CHECK(error_of("v 0 0 0\nv 1 0 0\nv 0 1 0\nf x 2 3\n").find("invalid vertex index 'x'") != std::string::npos);
    CHECK(error_of("vt\n").find("texture coordinate needs") != std::string::npos);
    CHECK(error_of("vn 1 2\n").find("normal needs x y z") != std::string::npos);
}

TEST(obj_error_reports_its_line_through_the_accessor) {
    try {
        parse_obj("v 0 0 0\n\n\nf 1 1\n");
        CHECK(false);
    } catch (const ObjError& e) {
        CHECK_EQ(e.line(), 4);
    }
}

TEST(obj_load_reports_a_missing_file) {
    bool threw = false;
    try {
        load_obj("/definitely/not/here.obj");
    } catch (const std::runtime_error& e) {
        threw = std::string(e.what()).find("cannot open OBJ file") != std::string::npos;
    }
    CHECK(threw);
}

TEST(obj_empty_file_gives_an_empty_mesh) {
    ObjModel m = parse_obj("");
    CHECK_EQ(m.triangle_count(), size_t(0));
    CHECK_EQ(obj_to_mesh(m).triangle_count(), size_t(0));
}
