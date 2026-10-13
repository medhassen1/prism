#include <filesystem>
#include <fstream>
#include <sstream>

#include "cli.h"
#include "harness.h"
#include "image.h"

using namespace prism;

static std::string tmp(const std::string& name) {
    return (std::filesystem::temp_directory_path() / ("prism_test_" + name)).string();
}

static std::string slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static std::string scene_path() { return std::string(PRISM_SOURCE_DIR) + "/scenes/spheres.scene"; }

TEST(cli_parses_all_options) {
    CliOptions o;
    std::string err;
    CHECK(parse_args({"scene.txt", "-o", "x.png", "-w", "320", "-H", "200", "-s", "9", "-d", "4",
                      "--seed", "77", "--tonemap", "reinhard", "-q"},
                     o, err));
    CHECK_EQ(o.scene_path, std::string("scene.txt"));
    CHECK_EQ(o.output_path, std::string("x.png"));
    CHECK_EQ(o.width, 320);
    CHECK_EQ(o.height, 200);
    CHECK_EQ(o.samples, 9);
    CHECK_EQ(o.depth, 4);
    CHECK_EQ(o.seed, 77ull);
    CHECK(o.tone == ToneMap::kReinhard);
    CHECK(o.quiet && o.width_given && o.samples_given && o.depth_given && o.tone_given);
}

TEST(cli_option_order_does_not_matter) {
    CliOptions o;
    std::string err;
    CHECK(parse_args({"-s", "5", "a.scene", "--width", "64"}, o, err));
    CHECK_EQ(o.scene_path, std::string("a.scene"));
    CHECK_EQ(o.width, 64);
}

TEST(cli_rejects_bad_arguments) {
    CliOptions o;
    std::string err;
    CHECK(!parse_args({}, o, err));
    CHECK(err.find("no scene") != std::string::npos);
    CliOptions p;
    CHECK(!parse_args({"a", "b"}, p, err));
    CHECK(err.find("unexpected argument") != std::string::npos);
    CliOptions q;
    CHECK(!parse_args({"a", "--bogus"}, q, err));
    CHECK(err.find("unknown option") != std::string::npos);
    CliOptions r;
    CHECK(!parse_args({"a", "-w"}, r, err));
    CHECK(err.find("missing value") != std::string::npos);
    CliOptions s;
    CHECK(!parse_args({"a", "-w", "abc"}, s, err));
    CHECK(err.find("invalid value") != std::string::npos);
    CliOptions t;
    CHECK(!parse_args({"a", "-s", "0"}, t, err));
    CliOptions u;
    CHECK(!parse_args({"a", "--tonemap", "sepia"}, u, err));
}

TEST(cli_help_and_version_need_no_scene) {
    std::ostringstream out, err;
    CHECK_EQ(run_cli({"--help"}, out, err), 0);
    CHECK(out.str().find("usage: prism") != std::string::npos);
    std::ostringstream out2, err2;
    CHECK_EQ(run_cli({"--version"}, out2, err2), 0);
    CHECK_EQ(out2.str(), std::string("prism ") + kVersion + "\n");
}

TEST(cli_usage_error_exit_code) {
    std::ostringstream out, err;
    CHECK_EQ(run_cli({}, out, err), 2);
    CHECK(err.str().find("usage:") != std::string::npos);
}

TEST(cli_missing_and_broken_scene_exit_codes) {
    std::ostringstream out, err;
    CHECK_EQ(run_cli({"/no/such/file.scene", "-q"}, out, err), 66);
    std::string bad = tmp("bad.scene");
    std::ofstream(bad) << "sphere 0 0 0 1 missing\n";
    std::ostringstream out2, err2;
    CHECK_EQ(run_cli({bad, "-q"}, out2, err2), 3);
    CHECK(err2.str().find("line 1") != std::string::npos);
    std::remove(bad.c_str());
}

TEST(cli_renders_ppm_and_png) {
    std::string ppm = tmp("out.ppm"), png = tmp("out.png");
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", ppm, "-w", "40", "-s", "2", "-q"}, out, err), 0);
    int w = 0, h = 0;
    std::vector<uint8_t> rgb;
    CHECK(decode_ppm(slurp(ppm), w, h, rgb));
    CHECK_EQ(w, 40);
    CHECK_EQ(h, 22);
    std::ostringstream out2, err2;
    CHECK_EQ(run_cli({scene_path(), "-o", png, "-w", "40", "-s", "2"}, out2, err2), 0);
    CHECK(slurp(png).compare(0, 4, "\x89PNG") == 0);
    CHECK(out2.str().find("wrote") != std::string::npos);
    CHECK(out2.str().find("mean luminance") != std::string::npos);
    std::remove(ppm.c_str());
    std::remove(png.c_str());
}

TEST(cli_unwritable_output_fails) {
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", "/nonexistent-dir/x.ppm", "-w", "8", "-s", "1", "-q"}, out, err), 73);
}

TEST(cli_uses_scene_defaults_unless_overridden) {
    std::string a = tmp("a.ppm"), b = tmp("b.ppm");
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", a, "-s", "1", "-q"}, out, err), 0);  // image 400 225 from file
    int w, h;
    std::vector<uint8_t> rgb;
    CHECK(decode_ppm(slurp(a), w, h, rgb));
    CHECK_EQ(w, 400);
    CHECK_EQ(h, 225);
    CHECK_EQ(run_cli({scene_path(), "-o", b, "-w", "50", "-s", "1", "-q"}, out, err), 0);
    CHECK(decode_ppm(slurp(b), w, h, rgb));
    CHECK_EQ(w, 50);
    std::remove(a.c_str());
    std::remove(b.c_str());
}

TEST(cli_same_seed_gives_identical_files) {
    std::string a = tmp("s1.ppm"), b = tmp("s2.ppm");
    std::ostringstream out, err;
    run_cli({scene_path(), "-o", a, "-w", "30", "-s", "3", "--seed", "9", "-q"}, out, err);
    run_cli({scene_path(), "-o", b, "-w", "30", "-s", "3", "--seed", "9", "-q"}, out, err);
    CHECK(slurp(a) == slurp(b));
    std::remove(a.c_str());
    std::remove(b.c_str());
}

TEST(cli_ascii_preview_prints_art) {
    std::string path = tmp("ascii.ppm");
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", path, "-w", "80", "-s", "1", "-q", "--ascii"}, out, err), 0);
    std::string s = out.str();
    CHECK(s.size() > 100);
    CHECK(s.find('\n') == 72 || s.find('\n') == size_t(72));
    std::remove(path.c_str());
}

TEST(cli_explicit_height_overrides_aspect_ratio) {
    std::string path = tmp("height.ppm");
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", path, "-w", "30", "-H", "30", "-s", "1", "-q"}, out, err), 0);
    int w, h;
    std::vector<uint8_t> rgb;
    CHECK(decode_ppm(slurp(path), w, h, rgb));
    CHECK_EQ(w, 30);
    CHECK_EQ(h, 30);
    std::remove(path.c_str());
}

TEST(cli_parses_acceleration_flags) {
    CliOptions o;
    std::string err;
    CHECK(parse_args({"a.scene", "--no-bvh", "--stats"}, o, err));
    CHECK(o.no_bvh);
    CHECK(o.stats);
    CliOptions d;
    CHECK(parse_args({"a.scene"}, d, err));
    CHECK(!d.no_bvh);
    CHECK(!d.stats);
}

TEST(cli_stats_counts_mesh_triangles) {
    std::string scene = std::string(PRISM_SOURCE_DIR) + "/scenes/meshes.scene";
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene, "-w", "8", "-H", "4", "-s", "1", "-q", "--stats", "-o", tmp("meshstats.ppm")}, out, err), 0);
    CHECK(out.str().find("meshes: ") != std::string::npos);
    CHECK(out.str().find(" triangles") != std::string::npos);
}

TEST(cli_stats_reports_bvh_and_no_bvh_turns_it_off) {
    std::string scene = std::string(PRISM_SOURCE_DIR) + "/scenes/gallery.scene";
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene, "-w", "16", "-H", "9", "-s", "1", "-q", "--stats", "-o", tmp("stats.ppm")}, out, err), 0);
    CHECK(out.str().find("bvh: ") != std::string::npos);
    CHECK(out.str().find("nodes") != std::string::npos);
    CHECK(out.str().find("bvh: off") == std::string::npos);

    std::ostringstream out2, err2;
    CHECK_EQ(run_cli({scene, "-w", "16", "-H", "9", "-s", "1", "-q", "--stats", "--no-bvh", "-o", tmp("stats.ppm")}, out2, err2), 0);
    CHECK(out2.str().find("bvh: off") != std::string::npos);
}
