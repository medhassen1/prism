#pragma once
#include <string>

#include "image.h"

namespace prism {

/// Render a downsampled grey-scale preview using a character ramp, for quick terminal checks.
/// `columns` is the output width; rows are halved to account for tall terminal cells.
std::string to_ascii(const Image& img, int columns = 72, ToneMap mode = ToneMap::kNone);

}  // namespace prism
