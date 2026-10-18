#include <cmath>

#include "harness.h"
#include "post.h"

using namespace prism;

namespace {
Image flat(int w, int h, Color c) {
    Image img(w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) img.at(x, y) = c;
    return img;
}
double total_red(const Image& img) {
    double t = 0;
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) t += img.at(x, y).x;
    return t;
}
}  // namespace

TEST(exposure_scales_by_powers_of_two) {
    Image img = flat(3, 2, {0.5, 0.25, 1.0});
    apply_exposure(img, 1.0);
    CHECK_EQ(img.at(1, 1), Color(1.0, 0.5, 2.0));
    apply_exposure(img, -2.0);
    CHECK_EQ(img.at(0, 0), Color(0.25, 0.125, 0.5));
    apply_exposure(img, 0.0);
    CHECK_EQ(img.at(2, 1), Color(0.25, 0.125, 0.5));
}

TEST(gaussian_kernel_is_normalised_symmetric_and_peaked) {
    for (double sigma : {0.1, 0.5, 1.0, 4.0}) {
        auto k = gaussian_kernel(sigma);
        double sum = 0;
        for (double v : k) sum += v;
        CHECK_NEAR(sum, 1.0, 1e-12);
        CHECK_EQ(k.size() % 2, size_t(1));
        for (size_t i = 0; i < k.size() / 2; ++i) CHECK_NEAR(k[i], k[k.size() - 1 - i], 1e-15);
        CHECK(k[k.size() / 2] >= k.front());
    }
    CHECK_EQ(gaussian_kernel(0.1).size(), size_t(1));
    CHECK_EQ(gaussian_kernel(2.0).size(), size_t(13));
}

TEST(bloom_leaves_images_below_the_threshold_untouched) {
    Image img = flat(16, 16, {0.7, 0.7, 0.7});
    Image before = img;
    apply_bloom(img);
    CHECK_EQ(img.at(8, 8), before.at(8, 8));
    CHECK_EQ(img.at(0, 0), before.at(0, 0));
}

TEST(bloom_spreads_energy_around_a_bright_pixel) {
    Image img = flat(41, 41, {0, 0, 0});
    img.at(20, 20) = {11, 11, 11};
    BloomOptions o;
    o.threshold = 1.0;
    o.radius = 0.05;
    o.strength = 0.5;
    apply_bloom(img, o);
    CHECK(img.at(20, 20).x > 11.0);
    CHECK(img.at(21, 20).x > 0.0);
    CHECK(img.at(25, 20).x > 0.0);
    CHECK(img.at(20, 21).x > img.at(20, 27).x);  // falls off with distance
    CHECK_NEAR(img.at(18, 20).x, img.at(22, 20).x, 1e-12);  // symmetric
    // Energy added is strength * excess (nothing leaks out of this large frame).
    CHECK_NEAR(total_red(img) - 11.0, 0.5 * 10.0, 0.05);
}

TEST(bloom_with_zero_strength_does_nothing) {
    Image img = flat(8, 8, {0, 0, 0});
    img.at(4, 4) = {50, 50, 50};
    BloomOptions o;
    o.strength = 0;
    apply_bloom(img, o);
    CHECK_EQ(img.at(5, 4), Color(0, 0, 0));
}

TEST(bloom_handles_tiny_and_empty_images) {
    Image empty;
    apply_bloom(empty);
    apply_exposure(empty, 2);
    Image one = flat(1, 1, {5, 5, 5});
    apply_bloom(one);
    CHECK(one.at(0, 0).x >= 5.0 && std::isfinite(one.at(0, 0).x));
}
