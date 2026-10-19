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

TEST(cli_parses_performance_and_post_options) {
    CliOptions o;
    std::string err;
    CHECK(parse_args({"s.scene", "-j", "4", "--tile", "32", "--pass-samples", "8", "--time", "2.5", "--snapshot", "0.5",
                      "--denoise", "--denoise-strength", "1.5", "--reference", "r.ppm", "--exposure", "-1", "--bloom", "0.3"},
                     o, err));
    CHECK_EQ(o.threads, 4);
    CHECK_EQ(o.tile, 32);
    CHECK_EQ(o.pass_samples, 8);
    CHECK_NEAR(o.time_limit, 2.5, 1e-12);
    CHECK_NEAR(o.snapshot, 0.5, 1e-12);
    CHECK(o.denoise && o.denoise_given);
    CHECK_NEAR(o.denoise_strength, 1.5, 1e-12);
    CHECK_EQ(o.reference_path, std::string("r.ppm"));
    CHECK(o.exposure_given && o.bloom_given);
    CHECK_NEAR(o.exposure, -1.0, 1e-12);
    CHECK_NEAR(o.bloom, 0.3, 1e-12);
    CliOptions p;
    CHECK(parse_args({"s.scene", "--threads", "0", "--no-denoise", "--tonemap", "filmic"}, p, err));
    CHECK_EQ(p.threads, 0);
    CHECK(p.denoise_given && !p.denoise);
    CHECK(p.tone == ToneMap::kFilmic);
}

TEST(cli_rejects_bad_performance_values) {
    for (const char* bad : {"-j -1", "-j 99999", "--tile 0", "--pass-samples 0", "--time -1", "--time abc", "--snapshot nan",
                            "--denoise-strength 0", "--exposure 99", "--bloom -2"}) {
        CliOptions o;
        std::string err;
        std::vector<std::string> args{"s.scene"};
        std::istringstream words(bad);
        std::string w;
        while (words >> w) args.push_back(w);
        CHECK(!parse_args(args, o, err));
        CHECK(err.find("invalid value") != std::string::npos);
    }
    CliOptions o;
    std::string err;
    CHECK(!parse_args({"s.scene", "--time"}, o, err));
    CHECK(err.find("missing value") != std::string::npos);
}

TEST(cli_threaded_render_matches_the_single_threaded_file) {
    std::string a = tmp("t1.ppm"), b = tmp("t4.ppm");
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", a, "-w", "48", "-s", "3", "-q", "-j", "1"}, out, err), 0);
    CHECK_EQ(run_cli({scene_path(), "-o", b, "-w", "48", "-s", "3", "-q", "-j", "4"}, out, err), 0);
    CHECK(slurp(a) == slurp(b));
    std::remove(a.c_str());
    std::remove(b.c_str());
}

TEST(cli_time_limit_stops_early_and_says_so) {
    std::string path = tmp("timed.ppm");
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", path, "-w", "64", "--time", "0.2", "--snapshot", "0.05", "-j", "2"}, out, err), 0);
    CHECK(out.str().find("stopped at the time limit") != std::string::npos);
    CHECK(out.str().find("passes") != std::string::npos);
    CHECK(err.str().find("snapshot after pass") != std::string::npos);
    CHECK(slurp(path).compare(0, 2, "P6") == 0);
    std::remove(path.c_str());
    std::remove((path + ".partial").c_str());
}

TEST(cli_denoises_and_reports_psnr_against_a_reference) {
    std::string ref = tmp("ref.ppm"), noisy = tmp("noisy.ppm");
    std::string cornell = std::string(PRISM_SOURCE_DIR) + "/scenes/cornell.scene";
    std::ostringstream out, err;
    CHECK_EQ(run_cli({cornell, "-o", ref, "-w", "48", "-s", "600", "-j", "0", "-q", "--seed", "9"}, out, err), 0);
    std::ostringstream out2, err2;
    CHECK_EQ(run_cli({cornell, "-o", noisy, "-w", "48", "-s", "8", "-j", "0", "--denoise", "--reference", ref}, out2, err2), 0);
    std::string text = out2.str();
    size_t at = text.find("psnr vs reference: ");
    CHECK(at != std::string::npos);
    double raw = std::atof(text.c_str() + at + 19);
    size_t mid = text.find("raw, ", at);
    CHECK(mid != std::string::npos);
    double denoised = std::atof(text.c_str() + mid + 5);
    CHECK(denoised > raw + 3.0);
    std::remove(ref.c_str());
    std::remove(noisy.c_str());
}

TEST(cli_reference_problems_are_reported) {
    std::string out_path = tmp("r1.ppm"), small = tmp("small.ppm");
    std::ostringstream o1, e1;
    CHECK_EQ(run_cli({scene_path(), "-o", small, "-w", "8", "-s", "1", "-q"}, o1, e1), 0);
    std::ostringstream o2, e2;
    CHECK_EQ(run_cli({scene_path(), "-o", out_path, "-w", "16", "-s", "1", "-q", "--reference", small}, o2, e2), 65);
    CHECK(e2.str().find("reference is 8x4") != std::string::npos);
    std::ostringstream o3, e3;
    CHECK_EQ(run_cli({scene_path(), "-o", out_path, "-w", "16", "-s", "1", "-q", "--reference", "/no/such.ppm"}, o3, e3), 66);
    std::remove(small.c_str());
    std::remove(out_path.c_str());
}

TEST(cli_exposure_and_bloom_change_the_output) {
    std::string base = tmp("e0.ppm"), bright = tmp("e1.ppm"), glow = tmp("e2.ppm");
    std::ostringstream out, err;
    CHECK_EQ(run_cli({scene_path(), "-o", base, "-w", "32", "-s", "2", "-q"}, out, err), 0);
    CHECK_EQ(run_cli({scene_path(), "-o", bright, "-w", "32", "-s", "2", "-q", "--exposure", "1"}, out, err), 0);
    CHECK(slurp(base) != slurp(bright));
    // Bloom needs something brighter than 1.0 to glow, which the lights scene's emitters provide.
    std::string lit = std::string(PRISM_SOURCE_DIR) + "/scenes/lights.scene", lit_glow = tmp("e3.ppm");
    CHECK_EQ(run_cli({lit, "-o", glow, "-w", "48", "-s", "4", "-q"}, out, err), 0);
    CHECK_EQ(run_cli({lit, "-o", lit_glow, "-w", "48", "-s", "4", "-q", "--bloom", "0.6"}, out, err), 0);
    CHECK(slurp(glow) != slurp(lit_glow));
    std::remove(lit_glow.c_str());
    std::remove(base.c_str());
    std::remove(bright.c_str());
    std::remove(glow.c_str());
}
