#include "ascii.h"
#include "harness.h"

using namespace prism;

TEST(ascii_black_and_white_extremes) {
    Image black(8, 8), white(8, 8);
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) white.at(x, y) = {1, 1, 1};
    std::string b = to_ascii(black, 8), w = to_ascii(white, 8);
    CHECK(b.find_first_not_of(" \n") == std::string::npos);
    CHECK(w.find_first_not_of("@\n") == std::string::npos);
}

TEST(ascii_halves_rows_for_tall_cells) {
    Image img(40, 40);
    std::string s = to_ascii(img, 20);
    int rows = 0;
    for (char c : s) rows += c == '\n';
    CHECK_EQ(rows, 10);  // 40 / (2 * 40/20)
    CHECK_EQ(s.find('\n'), size_t(20));
}

TEST(ascii_gradient_is_monotonic) {
    Image img(16, 4);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 16; ++x) img.at(x, y) = Color(1, 1, 1) * (x / 15.0);
    std::string s = to_ascii(img, 16);
    static const std::string ramp = " .:-=+*#%@";
    int prev = -1;
    for (char c : s.substr(0, 16)) {
        int idx = static_cast<int>(ramp.find(c));
        CHECK(idx >= prev);
        prev = idx;
    }
    CHECK(prev > 5);
}

TEST(ascii_handles_degenerate_input) {
    CHECK_EQ(to_ascii(Image(), 10), std::string());
    CHECK_EQ(to_ascii(Image(4, 4), 0), std::string());
    Image tiny(1, 1);
    CHECK_EQ(to_ascii(tiny, 80), std::string(" \n"));  // columns clamp to image width
}
