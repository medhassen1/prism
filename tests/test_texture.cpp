#include <filesystem>
#include <fstream>
#include <stdexcept>

#include "harness.h"
#include "image.h"
#include "texture.h"

using namespace prism;

namespace {
const Color kRed{1, 0, 0}, kBlue{0, 0, 1}, kBlack{0, 0, 0}, kWhite{1, 1, 1};
}

TEST(solid_texture_ignores_coordinates) {
    SolidColor t({0.2, 0.4, 0.6});
    CHECK_EQ(t.value(0, 0, {0, 0, 0}), Color(0.2, 0.4, 0.6));
    CHECK_EQ(t.value(5, -3, {9, 9, 9}), Color(0.2, 0.4, 0.6));
}

TEST(checker_alternates_across_cell_boundaries_in_every_axis) {
    CheckerTexture t(1.0, kRed, kBlue);
    CHECK_EQ(t.value(0, 0, {0.5, 0.5, 0.5}), kRed);
    CHECK_EQ(t.value(0, 0, {1.5, 0.5, 0.5}), kBlue);
    CHECK_EQ(t.value(0, 0, {0.5, 1.5, 0.5}), kBlue);
    CHECK_EQ(t.value(0, 0, {0.5, 0.5, 1.5}), kBlue);
    CHECK_EQ(t.value(0, 0, {1.5, 1.5, 0.5}), kRed);
    // Negative coordinates continue the pattern instead of mirroring it.
    CHECK_EQ(t.value(0, 0, {-0.5, 0.5, 0.5}), kBlue);
    CHECK_EQ(t.value(0, 0, {-1.5, 0.5, 0.5}), kRed);
}

TEST(checker_frequency_scales_the_cell_size) {
    CheckerTexture t(4.0, kRed, kBlue);  // cells are 0.25 wide
    CHECK_EQ(t.value(0, 0, {0.1, 0.1, 0.1}), kRed);
    CHECK_EQ(t.value(0, 0, {0.3, 0.1, 0.1}), kBlue);
    CheckerTexture bad(-2.0, kRed, kBlue);  // invalid frequency falls back to 1
    CHECK_EQ(bad.value(0, 0, {0.5, 0.5, 0.5}), kRed);
}

TEST(uv_checker_uses_surface_coordinates) {
    UvCheckerTexture t(4, 2, kBlack, kWhite);
    CHECK_EQ(t.value(0.1, 0.1, {99, 99, 99}), kBlack);
    CHECK_EQ(t.value(0.3, 0.1, {}), kWhite);
    CHECK_EQ(t.value(0.1, 0.6, {}), kWhite);
    CHECK_EQ(t.value(0.3, 0.6, {}), kBlack);
    CHECK_EQ(t.value(1.1, 0.1, {}), kBlack);  // u = 1.1 falls in cell 4 of 4 per unit, which is even
    CHECK_EQ(t.value(1.3, 0.1, {}), kWhite);  // cell 5 is odd
}

TEST(noise_texture_stays_between_its_two_colours) {
    for (NoiseStyle style : {NoiseStyle::kSmooth, NoiseStyle::kTurbulence, NoiseStyle::kMarble}) {
        NoiseTexture t(style, 3.0, kBlack, kWhite);
        double lo = 9, hi = -9;
        for (int i = 0; i < 500; ++i) {
            Color c = t.value(0, 0, {i * 0.13, i * 0.07, i * 0.21});
            CHECK(c.x >= 0 && c.x <= 1);
            CHECK_NEAR(c.x, c.y, 1e-12);
            lo = std::fmin(lo, c.x);
            hi = std::fmax(hi, c.x);
        }
        CHECK(hi - lo > 0.2);  // it is not constant
    }
}

TEST(noise_texture_pattern_matches_its_colour_blend) {
    NoiseTexture t(NoiseStyle::kSmooth, 2.0, kBlack, kWhite);
    Point3 p{0.3, 1.7, -2.2};
    CHECK_NEAR(t.value(0, 0, p).x, t.pattern(p), 1e-12);
    CHECK_EQ(t.value(0, 0, p), t.value(0.9, 0.1, p));  // independent of u and v
}

TEST(image_texture_samples_texels_and_interpolates) {
    // 2x2: top row red, blue; bottom row green, white.
    std::vector<uint8_t> rgb = {255, 0, 0, 0, 0, 255, 0, 255, 0, 255, 255, 255};
    ImageTexture t(2, 2, rgb, WrapMode::kClamp);
    CHECK_EQ(t.width(), 2);
    CHECK_EQ(t.height(), 2);
    // v = 1 is the top of the picture.
    Color tl = t.value(0.25, 0.75, {});
    CHECK_NEAR(tl.x, 1, 1e-9);
    CHECK_NEAR(tl.y, 0, 1e-9);
    Color tr = t.value(0.75, 0.75, {});
    CHECK_NEAR(tr.z, 1, 1e-9);
    Color bl = t.value(0.25, 0.25, {});
    CHECK_NEAR(bl.y, 1, 1e-9);
    // The exact centre blends all four texels equally.
    Color mid = t.value(0.5, 0.5, {});
    CHECK_NEAR(mid.x, 0.5, 1e-9);  // (1 + 0 + 0 + 1) / 4
    CHECK_NEAR(mid.y, 0.5, 1e-9);
}

TEST(image_texture_decodes_gamma_to_linear) {
    std::vector<uint8_t> rgb = {128, 128, 128};
    ImageTexture t(1, 1, rgb);
    double expected = (128 / 255.0) * (128 / 255.0);
    CHECK_NEAR(t.value(0.5, 0.5, {}).x, expected, 1e-9);
}

TEST(image_texture_wrap_modes) {
    std::vector<uint8_t> rgb = {255, 255, 255, 0, 0, 0};  // two pixels: white then black
    ImageTexture repeat(2, 1, rgb, WrapMode::kRepeat);
    ImageTexture clamp(2, 1, rgb, WrapMode::kClamp);
    CHECK_NEAR(repeat.value(0.25, 0.5, {}).x, repeat.value(1.25, 0.5, {}).x, 1e-9);
    CHECK_NEAR(repeat.value(0.25, 0.5, {}).x, repeat.value(-0.75, 0.5, {}).x, 1e-9);
    // Far outside, clamp holds the edge texel while repeat keeps cycling.
    CHECK_NEAR(clamp.value(-5, 0.5, {}).x, 1, 1e-9);
    CHECK_NEAR(clamp.value(7, 0.5, {}).x, 0, 1e-9);
}

TEST(image_texture_rejects_inconsistent_data) {
    bool threw = false;
    try {
        ImageTexture t(2, 2, std::vector<uint8_t>(5));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(image_texture_loads_ppm_files_and_reports_failures) {
    auto dir = std::filesystem::temp_directory_path() / "prism_texture_test";
    std::filesystem::create_directories(dir);
    Image img(2, 1);
    img.at(0, 0) = {1, 0, 0};
    img.at(1, 0) = {0, 0, 1};
    std::ofstream(dir / "t.ppm", std::ios::binary) << encode_ppm(img);
    auto tex = ImageTexture::from_ppm_file((dir / "t.ppm").string());
    CHECK_EQ(tex->width(), 2);
    Color left = tex->value(0.25, 0.5, {});
    CHECK_NEAR(left.x, 1, 1e-6);

    std::ofstream(dir / "bad.ppm") << "P3\n1 1\n255\n0 0 0\n";
    bool threw = false;
    try {
        ImageTexture::from_ppm_file((dir / "bad.ppm").string());
    } catch (const std::runtime_error& e) {
        threw = std::string(e.what()).find("not a binary P6") != std::string::npos;
    }
    CHECK(threw);
    threw = false;
    try {
        ImageTexture::from_ppm_file((dir / "missing.ppm").string());
    } catch (const std::runtime_error& e) {
        threw = std::string(e.what()).find("cannot open image") != std::string::npos;
    }
    CHECK(threw);
}
