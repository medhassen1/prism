#include "ascii.h"

#include <algorithm>
#include <cstring>

namespace prism {

std::string to_ascii(const Image& img, int columns, ToneMap mode) {
    if (img.width() == 0 || img.height() == 0 || columns <= 0) return "";
    static const char kRamp[] = " .:-=+*#%@";
    const int levels = static_cast<int>(std::strlen(kRamp)) - 1;
    columns = std::min(columns, img.width());
    const double cell_w = static_cast<double>(img.width()) / columns;
    const double cell_h = cell_w * 2.0;  // terminal cells are about twice as tall as wide
    const int rows = std::max(1, static_cast<int>(img.height() / cell_h));

    std::string out;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            int x0 = static_cast<int>(c * cell_w), x1 = std::max(x0 + 1, static_cast<int>((c + 1) * cell_w));
            int y0 = static_cast<int>(r * cell_h), y1 = std::max(y0 + 1, static_cast<int>((r + 1) * cell_h));
            x1 = std::min(x1, img.width());
            y1 = std::min(y1, img.height());
            double sum = 0;
            int n = 0;
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x) {
                    Color t = tone_map(img.at(x, y), mode);
                    sum += linear_to_gamma(luminance(t));
                    ++n;
                }
            double v = n ? sum / n : 0;
            int idx = std::clamp(static_cast<int>(v * (levels + 1)), 0, levels);
            out.push_back(kRamp[idx]);
        }
        out.push_back('\n');
    }
    return out;
}

}  // namespace prism
