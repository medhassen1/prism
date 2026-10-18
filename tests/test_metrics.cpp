#include <cmath>
#include <stdexcept>

#include "harness.h"
#include "metrics.h"

using namespace prism;

namespace {
Image flat(int w, int h, Color c) {
    Image img(w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) img.at(x, y) = c;
    return img;
}
}  // namespace

TEST(identical_images_have_zero_error_and_capped_psnr) {
    Image a = flat(4, 3, {0.3, 0.5, 0.7});
    CHECK_NEAR(mse(a, a), 0.0, 1e-15);
    CHECK_NEAR(psnr(a, a), 100.0, 1e-12);
    CHECK_NEAR(mean_abs_error(a, a), 0.0, 1e-15);
}

TEST(mse_is_measured_after_gamma_encoding) {
    Image black = flat(2, 2, {0, 0, 0});
    Image white = flat(2, 2, {1, 1, 1});
    CHECK_NEAR(mse(black, white), 1.0, 1e-12);
    CHECK_NEAR(psnr(black, white), 0.0, 1e-9);
    Image quarter = flat(2, 2, {0.25, 0.25, 0.25});  // gamma 2.0 encodes to 0.5
    CHECK_NEAR(mse(black, quarter), 0.25, 1e-12);
    CHECK_NEAR(psnr(black, quarter), 10 * std::log10(4.0), 1e-9);
}

TEST(values_above_one_clamp_without_a_tone_map) {
    CHECK_NEAR(mse(flat(1, 1, {1, 1, 1}), flat(1, 1, {5, 5, 5})), 0.0, 1e-12);
    // Reinhard keeps them distinguishable.
    CHECK(mse(flat(1, 1, {1, 1, 1}), flat(1, 1, {5, 5, 5}), ToneMap::kReinhard) > 0.001);
}

TEST(psnr_is_higher_for_the_closer_image) {
    Image ref = flat(8, 8, {0.4, 0.4, 0.4});
    Image near = flat(8, 8, {0.41, 0.4, 0.4});
    Image far = flat(8, 8, {0.6, 0.4, 0.4});
    CHECK(psnr(ref, near) > psnr(ref, far));
}

TEST(mean_absolute_error_is_linear) {
    Image a = flat(2, 2, {1, 2, 3});
    Image b = flat(2, 2, {2, 2, 1});
    CHECK_NEAR(mean_abs_error(a, b), (1 + 0 + 2) / 3.0, 1e-12);
}

TEST(mismatched_sizes_are_rejected) {
    bool threw = false;
    try {
        mse(flat(2, 2, {0, 0, 0}), flat(3, 2, {0, 0, 0}));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    threw = false;
    try {
        mean_abs_error(flat(1, 1, {0, 0, 0}), flat(1, 2, {0, 0, 0}));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(empty_images_compare_as_equal) {
    CHECK_NEAR(mse(Image(), Image()), 0.0, 1e-15);
}

TEST(rgb8_psnr_matches_the_textbook_formula) {
    std::vector<uint8_t> a(30, 100), b(30, 100);
    CHECK_NEAR(psnr_rgb8(a, b), 100.0, 1e-12);
    b.assign(30, 110);
    CHECK_NEAR(psnr_rgb8(a, b), 20.0 * std::log10(255.0 / 10.0), 1e-9);
    bool threw = false;
    try {
        psnr_rgb8(a, std::vector<uint8_t>(29, 0));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_NEAR(psnr_rgb8({}, {}), 100.0, 1e-12);
}
