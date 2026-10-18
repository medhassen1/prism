#pragma once
#include "aov.h"
#include "image.h"

namespace prism {

struct DenoiseOptions {
    int iterations = 5;          // a-trous passes; the filter footprint doubles each time (1, 2, 4, ...)
    double sigma_color = 0.6;    // colour similarity needed to share light; shrinks every pass
    double sigma_normal = 64.0;  // sharpness of the normal falloff (a power of the dot product)
    double sigma_depth = 0.6;    // depth difference tolerated, relative to the pixel's own depth
    bool demodulate = true;      // filter light only, then multiply the surface colour back in
};

/// Edge-avoiding a-trous wavelet filter (Dammertz et al. 2010) guided by albedo, normal and depth
/// buffers from the same render. Removes Monte Carlo noise while keeping geometric edges and
/// texture detail. `aov` must match `color` in size.
Image denoise(const Image& color, const AovBuffers& aov, const DenoiseOptions& options = {});

}  // namespace prism
