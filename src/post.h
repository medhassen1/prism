#pragma once
#include "image.h"

namespace prism {

struct BloomOptions {
    double threshold = 1.0;  // linear brightness above which pixels start to glow
    double radius = 0.03;    // blur width as a fraction of the image width
    double strength = 0.35;  // how much of the blurred glow is added back
};

/// Multiply every pixel by 2^stops (photographic exposure compensation).
void apply_exposure(Image& img, double stops);

/// Add a soft glow around bright regions: keep what exceeds the threshold, blur it with a
/// separable Gaussian, and add it back scaled by `strength`.
void apply_bloom(Image& img, const BloomOptions& options = {});

/// Normalised one-dimensional Gaussian taps for `sigma` pixels, truncated at three sigma.
std::vector<double> gaussian_kernel(double sigma);

}  // namespace prism
