#pragma once
#include <cstdint>
#include <vector>

#include "image.h"

namespace prism {

/// Mean squared error between two images after tone mapping and gamma encoding, so the number
/// reflects what a viewer would see. Both channels are in [0, 1]. The images must be the same size.
double mse(const Image& a, const Image& b, ToneMap mode = ToneMap::kNone);

/// Peak signal-to-noise ratio in dB (higher is closer); capped at 100 for identical images.
double psnr(const Image& a, const Image& b, ToneMap mode = ToneMap::kNone);

/// PSNR in dB between two interleaved 8-bit RGB buffers of equal length (for example a rendered
/// image and a reference PPM); capped at 100 for identical data.
double psnr_rgb8(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b);

/// Mean absolute difference of linear radiance, useful for HDR comparisons.
double mean_abs_error(const Image& a, const Image& b);

}  // namespace prism
