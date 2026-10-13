#pragma once
#include <iosfwd>
#include <string>
#include <vector>

#include "color.h"

namespace prism {

struct CliOptions {
    std::string scene_path;
    std::string output_path = "out.ppm";
    int width = 400;
    int height = 0;
    int samples = 50;
    int depth = 20;
    unsigned long long seed = 1;
    bool width_given = false, samples_given = false, depth_given = false;
    bool tone_given = false;
    ToneMap tone = ToneMap::kNone;
    bool quiet = false;
    bool ascii = false;
    bool no_bvh = false;
    bool stats = false;
    bool help = false;
    bool version = false;
};

extern const char* const kUsage;
constexpr const char* kVersion = "0.1.0";

/// Parse command line arguments (excluding argv[0]). Returns false and sets `error` on failure.
bool parse_args(const std::vector<std::string>& args, CliOptions& out, std::string& error);

/// Full command: parse, load the scene, render, write the image. Returns the exit code.
int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);

}  // namespace prism
