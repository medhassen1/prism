#include <stdexcept>

#include "denoise.h"
#include "harness.h"
#include "metrics.h"
#include "render.h"

using namespace prism;

namespace {

Scene test_scene() {
    return parse_scene(
        "camera from 0 2 5 at 0 0.8 0 fov 40\n"
        "texture board checker 3 0.2 0.2 0.2 0.9 0.9 0.9\n"
        "material floor lambertian texture board\n"
        "material red lambertian 0.8 0.15 0.1\n"
        "material mirror metal 0.9 0.9 0.9 0\n"
        "plane 0 0 0 0 1 0 floor\n"
        "sphere -1.1 0.8 0 0.8 red\n"
        "sphere 1.2 0.7 0.3 0.7 mirror\n"
        "light area -1.5 4 -1 3 0 0 0 0 2 6 6 6\n");
}

RenderSettings settings(int spp, uint64_t seed) {
    RenderSettings rs;
    rs.width = 64;
    rs.height = 36;
    rs.samples = spp;
    rs.max_depth = 6;
    rs.seed = seed;
    rs.threads = 0;
    rs.collect_aov = true;
    return rs;
}

Image flat_image(int w, int h, Color c) {
    Image img(w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) img.at(x, y) = c;
    return img;
}

AovBuffers flat_aov(int w, int h) {
    AovBuffers a(w, h);
    for (size_t i = 0; i < a.albedo.size(); ++i) {
        a.albedo[i] = {1, 1, 1};
        a.normal[i] = {0, 1, 0};
        a.depth[i] = 5;
    }
    return a;
}

}  // namespace

TEST(denoising_moves_a_noisy_render_closer_to_the_converged_image) {
    Scene s = test_scene();
    RenderResult ref = render_passes(s, settings(1500, 99));
    RenderResult noisy = render_passes(s, settings(8, 5));
    Image clean = denoise(noisy.image, noisy.aov);
    double before = psnr(noisy.image, ref.image, ToneMap::kReinhard);
    double after = psnr(clean, ref.image, ToneMap::kReinhard);
    std::cerr << "psnr before " << before << " dB, after " << after << " dB\n";
    CHECK(after > before + 2.0);
}

TEST(denoising_helps_across_several_noise_realisations) {
    Scene s = test_scene();
    RenderResult ref = render_passes(s, settings(1000, 123));
    for (uint64_t seed : {1, 2, 3}) {
        RenderResult noisy = render_passes(s, settings(4, seed));
        Image clean = denoise(noisy.image, noisy.aov);
        CHECK(psnr(clean, ref.image, ToneMap::kReinhard) > psnr(noisy.image, ref.image, ToneMap::kReinhard));
    }
}

TEST(a_constant_image_is_unchanged) {
    Image img = flat_image(20, 12, {0.3, 0.5, 0.7});
    Image out = denoise(img, flat_aov(20, 12));
    for (int y = 0; y < 12; ++y)
        for (int x = 0; x < 20; ++x) CHECK_NEAR(out.at(x, y).y, 0.5, 1e-9);
}

TEST(zero_iterations_returns_the_input_up_to_demodulation_rounding) {
    Image img = flat_image(6, 6, {0.4, 0.2, 0.1});
    img.at(2, 3) = {3, 3, 3};
    DenoiseOptions o;
    o.iterations = 0;
    Image out = denoise(img, flat_aov(6, 6), o);
    CHECK_NEAR(out.at(2, 3).x, 3.0, 1e-12);
    CHECK_NEAR(out.at(0, 0).z, 0.1, 1e-12);
}

TEST(noise_in_a_flat_region_is_averaged_away) {
    const int w = 32, h = 32;
    Image img = flat_image(w, h, {0.5, 0.5, 0.5});
    Rng rng(4);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) img.at(x, y) = Color(0.5, 0.5, 0.5) + Color(1, 1, 1) * rng.uniform(-0.15, 0.15);
    auto variance = [&](const Image& im) {
        double mean = 0, v = 0;
        for (int y = 8; y < 24; ++y)
            for (int x = 8; x < 24; ++x) mean += im.at(x, y).x;
        mean /= 256;
        for (int y = 8; y < 24; ++y)
            for (int x = 8; x < 24; ++x) v += (im.at(x, y).x - mean) * (im.at(x, y).x - mean);
        return v / 256;
    };
    Image out = denoise(img, flat_aov(w, h));
    CHECK(variance(out) < variance(img) * 0.2);
}

TEST(geometry_edges_in_the_buffers_stop_light_leaking_across) {
    const int w = 24, h = 8;
    Image img(w, h);
    AovBuffers aov = flat_aov(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            bool right = x >= w / 2;
            img.at(x, y) = right ? Color(1, 1, 1) : Color(0.1, 0.1, 0.1);
            aov.normal[aov.index(x, y)] = right ? Vec3(0, 0, 1) : Vec3(0, 1, 0);
            aov.depth[aov.index(x, y)] = right ? 9 : 3;
        }
    }
    Image out = denoise(img, aov);
    CHECK_NEAR(out.at(w / 2 - 1, 4).x, 0.1, 0.01);
    CHECK_NEAR(out.at(w / 2, 4).x, 1.0, 0.01);
}

TEST(texture_detail_survives_because_albedo_is_demodulated) {
    const int w = 16, h = 16;
    Image img(w, h);
    AovBuffers aov = flat_aov(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            double albedo = (x / 2 + y / 2) % 2 == 0 ? 0.9 : 0.1;  // checker pattern, same geometry
            aov.albedo[aov.index(x, y)] = {albedo, albedo, albedo};
            img.at(x, y) = Color(albedo, albedo, albedo) * 2.0;  // constant irradiance of 2
        }
    }
    Image out = denoise(img, aov);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) CHECK_NEAR(out.at(x, y).x, aov.albedo[aov.index(x, y)].x * 2.0, 1e-6);
    // Without demodulation the checker gets blurred.
    DenoiseOptions raw;
    raw.demodulate = false;
    Image blurred = denoise(img, aov, raw);
    CHECK(std::fabs(blurred.at(1, 1).x - img.at(1, 1).x) > 0.05);
}

TEST(mismatched_buffers_are_rejected) {
    Image img = flat_image(4, 4, {1, 1, 1});
    bool threw = false;
    try {
        denoise(img, flat_aov(5, 4));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    threw = false;
    try {
        denoise(img, AovBuffers());
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

TEST(output_stays_finite_with_fireflies_and_misses) {
    const int w = 10, h = 10;
    Image img = flat_image(w, h, {0.2, 0.2, 0.2});
    img.at(5, 5) = {1e6, 1e6, 1e6};
    AovBuffers aov = flat_aov(w, h);
    aov.depth[aov.index(0, 0)] = kMissDepth;
    aov.normal[aov.index(0, 0)] = {0, 0, 0};
    Image out = denoise(img, aov);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) CHECK(std::isfinite(out.at(x, y).x) && std::isfinite(out.at(x, y).z));
    CHECK(out.at(5, 5).x < 1e6);
}
