#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "color.h"

namespace prism {

struct ImageStats {
    double mean_luminance = 0;
    double max_luminance = 0;
    size_t non_finite = 0;  // pixels containing NaN or infinity, which signal a renderer bug
};

/// A linear-light floating point framebuffer.
class Image {
public:
    Image() = default;
    Image(int width, int height) : w_(width), h_(height), pixels_(static_cast<size_t>(width) * height) {}

    int width() const { return w_; }
    int height() const { return h_; }
    Color& at(int x, int y) { return pixels_[static_cast<size_t>(y) * w_ + x]; }
    const Color& at(int x, int y) const { return pixels_[static_cast<size_t>(y) * w_ + x]; }

    /// Tone map and gamma encode into interleaved 8-bit RGB, row 0 at the top.
    std::vector<uint8_t> to_rgb8(ToneMap mode = ToneMap::kNone) const;

    Color average() const;
    ImageStats stats() const;

private:
    int w_ = 0, h_ = 0;
    std::vector<Color> pixels_;
};

/// Encode as binary PPM (P6).
std::string encode_ppm(const Image& img, ToneMap mode = ToneMap::kNone);
/// Encode as PNG using stored (uncompressed) deflate blocks.
std::string encode_png(const Image& img, ToneMap mode = ToneMap::kNone);

bool write_file(const std::string& path, const std::string& bytes);

/// Parse a binary P6 PPM; returns false on malformed input.
bool decode_ppm(const std::string& bytes, int& width, int& height, std::vector<uint8_t>& rgb);

uint32_t crc32(const uint8_t* data, size_t n, uint32_t seed = 0);
uint32_t adler32(const uint8_t* data, size_t n);
/// FNV-1a over bytes, used for golden image checks.
uint64_t fnv1a64(const std::vector<uint8_t>& bytes);

}  // namespace prism
