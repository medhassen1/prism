#include "cli.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

#include "ascii.h"
#include "denoise.h"
#include "image.h"
#include "metrics.h"
#include "post.h"
#include "render.h"
#include "scene.h"

namespace prism {

const char* const kUsage =
    "usage: prism SCENE [options]\n"
    "\n"
    "options:\n"
    "  -o, --output FILE   output image, .ppm or .png (default out.ppm)\n"
    "  -w, --width N       image width in pixels (default 400)\n"
    "  -H, --height N      image height; derived from the aspect ratio when omitted\n"
    "  -s, --samples N     samples per pixel (default 50)\n"
    "  -d, --depth N       maximum ray bounces (default 20)\n"
    "      --seed N        random seed (default 1)\n"
    "      --tonemap M     none, reinhard, aces or filmic\n"
    "      --exposure EV   exposure compensation in stops (default 0)\n"
    "      --bloom S       add a glow around bright areas with strength S (0 = off)\n"
    "  -j, --threads N     worker threads; 0 uses every core (default 1)\n"
    "      --tile N        tile edge in pixels (default 16)\n"
    "      --pass-samples N  samples per progressive pass (default: all in one)\n"
    "      --time SEC      stop after the first pass that ends past SEC seconds\n"
    "      --snapshot SEC  rewrite the output every SEC seconds while rendering\n"
    "      --denoise       filter noise using albedo, normal and depth buffers\n"
    "      --denoise-strength X  scale the colour tolerance of the filter (default 1)\n"
    "      --reference F   report PSNR against a reference PPM (before and after denoising)\n"
    "  -q, --quiet         no progress output\n"
    "      --ascii         also print a terminal preview of the result\n"
    "      --no-bvh        test every object per ray instead of using the BVH\n"
    "      --stats         print scene and acceleration structure statistics\n"
    "  -h, --help          show this help\n"
    "      --version       print the version\n";

namespace {

bool parse_int(const std::string& s, long long lo, long long hi, long long& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    long long v = std::strtoll(s.c_str(), &end, 10);
    if (*end != '\0' || v < lo || v > hi) return false;
    out = v;
    return true;
}

bool parse_double(const std::string& s, double lo, double hi, double& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    if (*end != '\0' || !(v >= lo && v <= hi)) return false;  // also rejects NaN
    out = v;
    return true;
}

bool ends_with(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

}  // namespace

bool parse_args(const std::vector<std::string>& args, CliOptions& o, std::string& error) {
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        auto value = [&](const char* name, std::string& dst) {
            if (i + 1 >= args.size()) {
                error = std::string("missing value for ") + name;
                return false;
            }
            dst = args[++i];
            return true;
        };
        auto int_value = [&](const char* name, long long lo, long long hi, long long& dst) {
            std::string s;
            if (!value(name, s)) return false;
            if (!parse_int(s, lo, hi, dst)) {
                error = std::string("invalid value for ") + name + ": '" + s + "'";
                return false;
            }
            return true;
        };
        auto double_value = [&](const char* name, double lo, double hi, double& dst) {
            std::string s;
            if (!value(name, s)) return false;
            if (!parse_double(s, lo, hi, dst)) {
                error = std::string("invalid value for ") + name + ": '" + s + "'";
                return false;
            }
            return true;
        };
        long long n = 0;
        if (a == "-h" || a == "--help") {
            o.help = true;
        } else if (a == "--version") {
            o.version = true;
        } else if (a == "-q" || a == "--quiet") {
            o.quiet = true;
        } else if (a == "--ascii") {
            o.ascii = true;
        } else if (a == "--no-bvh") {
            o.no_bvh = true;
        } else if (a == "--stats") {
            o.stats = true;
        } else if (a == "-o" || a == "--output") {
            if (!value("--output", o.output_path)) return false;
        } else if (a == "-w" || a == "--width") {
            if (!int_value("--width", 1, 16384, n)) return false;
            o.width = static_cast<int>(n);
            o.width_given = true;
        } else if (a == "-H" || a == "--height") {
            if (!int_value("--height", 1, 16384, n)) return false;
            o.height = static_cast<int>(n);
        } else if (a == "-s" || a == "--samples") {
            if (!int_value("--samples", 1, 1000000, n)) return false;
            o.samples = static_cast<int>(n);
            o.samples_given = true;
        } else if (a == "-d" || a == "--depth") {
            if (!int_value("--depth", 1, 1000, n)) return false;
            o.depth = static_cast<int>(n);
            o.depth_given = true;
        } else if (a == "--seed") {
            if (!int_value("--seed", 0, 9223372036854775807ll, n)) return false;
            o.seed = static_cast<unsigned long long>(n);
        } else if (a == "--tonemap") {
            std::string m;
            if (!value("--tonemap", m)) return false;
            if (m == "none") o.tone = ToneMap::kNone;
            else if (m == "reinhard") o.tone = ToneMap::kReinhard;
            else if (m == "aces") o.tone = ToneMap::kAces;
            else if (m == "filmic") o.tone = ToneMap::kFilmic;
            else {
                error = "unknown tone map '" + m + "'";
                return false;
            }
            o.tone_given = true;
        } else if (a == "-j" || a == "--threads") {
            if (!int_value("--threads", 0, 1024, n)) return false;
            o.threads = static_cast<int>(n);
        } else if (a == "--tile") {
            if (!int_value("--tile", 1, 4096, n)) return false;
            o.tile = static_cast<int>(n);
        } else if (a == "--pass-samples") {
            if (!int_value("--pass-samples", 1, 1000000, n)) return false;
            o.pass_samples = static_cast<int>(n);
        } else if (a == "--time") {
            if (!double_value("--time", 0.0, 1e7, o.time_limit)) return false;
        } else if (a == "--snapshot") {
            if (!double_value("--snapshot", 0.0, 1e7, o.snapshot)) return false;
        } else if (a == "--denoise") {
            o.denoise = true;
            o.denoise_given = true;
        } else if (a == "--no-denoise") {
            o.denoise = false;
            o.denoise_given = true;
        } else if (a == "--denoise-strength") {
            if (!double_value("--denoise-strength", 0.01, 100.0, o.denoise_strength)) return false;
        } else if (a == "--reference") {
            if (!value("--reference", o.reference_path)) return false;
        } else if (a == "--exposure") {
            if (!double_value("--exposure", -20.0, 20.0, o.exposure)) return false;
            o.exposure_given = true;
        } else if (a == "--bloom") {
            if (!double_value("--bloom", 0.0, 100.0, o.bloom)) return false;
            o.bloom_given = true;
        } else if (!a.empty() && a[0] == '-') {
            error = "unknown option '" + a + "'";
            return false;
        } else if (o.scene_path.empty()) {
            o.scene_path = a;
        } else {
            error = "unexpected argument '" + a + "'";
            return false;
        }
    }
    if (!o.help && !o.version && o.scene_path.empty()) {
        error = "no scene file given";
        return false;
    }
    return true;
}

int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    CliOptions o;
    std::string error;
    if (!parse_args(args, o, error)) {
        err << "prism: " << error << "\n\n" << kUsage;
        return 2;
    }
    if (o.help) {
        out << kUsage;
        return 0;
    }
    if (o.version) {
        out << "prism " << kVersion << "\n";
        return 0;
    }

    Scene scene;
    try {
        scene = load_scene(o.scene_path);
    } catch (const SceneError& e) {
        err << o.scene_path << ": " << e.what() << "\n";
        return 3;
    } catch (const std::exception& e) {
        err << "prism: " << e.what() << "\n";
        return 66;
    }

    if (o.no_bvh) scene.drop_accel();
    if (o.stats) {
        out << "objects: " << scene.world.size() << "\n";
        if (!scene.mesh_cache.empty()) {
            out << "meshes: " << scene.mesh_cache.size() << " distinct, " << scene.mesh_triangle_count() << " triangles\n";
        }
        if (scene.accel) {
            const BVH::Stats& b = scene.bvh_stats;
            out << "bvh: " << b.objects << " bounded objects, " << b.nodes << " nodes, " << b.leaves
                << " leaves, depth " << b.max_depth << ", largest leaf " << b.max_leaf_size
                << ", SAH cost " << b.sah_cost << "\n";
            out << "unbounded objects: " << scene.unbounded_objects << "\n";
        } else {
            out << "bvh: off\n";
        }
    }

    RenderSettings requested;
    requested.width = o.width;
    requested.height = o.height;
    requested.samples = o.samples;
    requested.max_depth = o.depth;
    requested.seed = o.seed;
    RenderSettings settings =
        resolve_settings(scene, requested, o.width_given || o.height > 0, o.samples_given, o.depth_given);
    if (!o.tone_given) o.tone = scene.tone_map;

    settings.threads = o.threads;
    settings.tile = o.tile;
    settings.pass_samples = o.pass_samples;
    settings.time_limit = o.time_limit;
    // A time budget on its own means "keep refining until time is up".
    if (o.time_limit > 0 && !o.samples_given) settings.samples = 100000;
    const bool use_denoise = o.denoise_given ? o.denoise : scene.denoise;
    settings.collect_aov = use_denoise;

    const double exposure = o.exposure_given ? o.exposure : scene.exposure;
    bool use_bloom = scene.bloom;
    BloomOptions bloom = scene.bloom_options;
    if (o.bloom_given) {
        use_bloom = o.bloom > 0;
        bloom.strength = o.bloom;
    }
    // Everything that happens between the linear render and the tone map.
    auto finish = [&](Image img) {
        if (exposure != 0) apply_exposure(img, exposure);
        if (use_bloom) apply_bloom(img, bloom);
        return img;
    };
    auto encode = [&](const Image& img) {
        return ends_with(o.output_path, ".png") ? encode_png(img, o.tone) : encode_ppm(img, o.tone);
    };
    auto write_atomically = [&](const Image& img) {
        const std::string tmp_path = o.output_path + ".partial";
        if (!write_file(tmp_path, encode(img))) return false;
        std::error_code ec;
        std::filesystem::rename(tmp_path, o.output_path, ec);
        return !ec;
    };

    auto start = std::chrono::steady_clock::now();
    auto last_snapshot = start;
    int last_pct = -1;
    PassCallback on_pass;
    if (o.snapshot > 0) {
        on_pass = [&](const Image& current, int done, int pass) {
            auto now = std::chrono::steady_clock::now();
            if (std::chrono::duration<double>(now - last_snapshot).count() >= o.snapshot) {
                last_snapshot = now;
                if (write_atomically(finish(current)) && !o.quiet) {
                    err << "snapshot after pass " << pass + 1 << " (" << done << " spp)\n";
                }
            }
            return true;
        };
    }
    RenderResult result = render_passes(scene, settings, on_pass, [&](int done, int total) {
        if (o.quiet) return;
        int pct = done * 100 / total;
        if (pct != last_pct && pct % 10 == 0) {
            err << "rendering " << pct << "%\n";
            last_pct = pct;
        }
    });
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    Image noisy = finish(result.image);
    Image img = noisy;
    if (use_denoise) {
        DenoiseOptions d;
        d.sigma_color *= o.denoise_strength;
        img = finish(denoise(result.image, result.aov, d));
    }

    if (!o.reference_path.empty()) {
        std::ifstream f(o.reference_path, std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        int rw = 0, rh = 0;
        std::vector<uint8_t> ref;
        if (!f || !decode_ppm(ss.str(), rw, rh, ref)) {
            err << "prism: cannot read reference PPM '" << o.reference_path << "'\n";
            return 66;
        }
        if (rw != img.width() || rh != img.height()) {
            err << "prism: reference is " << rw << "x" << rh << " but the render is " << img.width() << "x"
                << img.height() << "\n";
            return 65;
        }
        out << "psnr vs reference: " << psnr_rgb8(noisy.to_rgb8(o.tone), ref) << " dB";
        if (use_denoise) out << " raw, " << psnr_rgb8(img.to_rgb8(o.tone), ref) << " dB denoised";
        out << "\n";
    }

    if (!write_atomically(img)) {
        err << "prism: cannot write '" << o.output_path << "'\n";
        return 73;
    }
    if (o.ascii) out << to_ascii(img, 72, o.tone);
    if (!o.quiet) {
        out << "wrote " << o.output_path << " (" << img.width() << "x" << img.height() << ", " << result.samples
            << " spp";
        if (result.passes > 1) out << " in " << result.passes << " passes";
        if (result.stopped_early) out << ", stopped at the time limit";
        out << ", " << secs << "s)\n";
        ImageStats st = img.stats();
        out << "mean luminance " << st.mean_luminance << ", peak " << st.max_luminance << "\n";
        if (st.non_finite > 0) {
            err << "warning: " << st.non_finite << " pixels were NaN or infinite\n";
        }
    }
    return 0;
}

}  // namespace prism
