#include "harness.h"
#include "image.h"

using namespace prism;

TEST(image_pixels_and_average) {
    Image img(2, 2);
    img.at(0, 0) = {1, 0, 0};
    img.at(1, 1) = {0, 1, 0};
    CHECK_EQ(img.at(0, 0), Color(1, 0, 0));
    Color avg = img.average();
    CHECK_NEAR(avg.x, 0.25, 1e-12);
    CHECK_NEAR(avg.y, 0.25, 1e-12);
    CHECK_EQ(Image().average(), Color(0, 0, 0));
}

TEST(ppm_round_trip) {
    Image img(3, 2);
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 3; ++x) img.at(x, y) = {x / 3.0, y / 2.0, 1.0};
    std::string ppm = encode_ppm(img);
    CHECK(ppm.rfind("P6\n3 2\n255\n", 0) == 0);
    CHECK_EQ(ppm.size(), std::string("P6\n3 2\n255\n").size() + 18);
    int w = 0, h = 0;
    std::vector<uint8_t> rgb;
    CHECK(decode_ppm(ppm, w, h, rgb));
    CHECK_EQ(w, 3);
    CHECK_EQ(h, 2);
    CHECK(rgb == img.to_rgb8());
}

TEST(ppm_decode_rejects_bad_input) {
    int w, h;
    std::vector<uint8_t> rgb;
    CHECK(!decode_ppm("", w, h, rgb));
    CHECK(!decode_ppm("P3\n1 1\n255\n  ", w, h, rgb));
    CHECK(!decode_ppm("P6\n2 2\n255\nabc", w, h, rgb));  // truncated pixel data
    CHECK(!decode_ppm("P6\n0 2\n255\n", w, h, rgb));
}

TEST(checksums_match_known_values) {
    const uint8_t abc[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    CHECK_EQ(crc32(abc, 9), uint32_t(0xCBF43926u));
    CHECK_EQ(adler32(abc, 9), uint32_t(0x091E01DEu));
    CHECK_EQ(fnv1a64({}), uint64_t(0xcbf29ce484222325ull));
}

TEST(png_has_valid_structure) {
    Image img(4, 3);
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 4; ++x) img.at(x, y) = {0.5, 0.25, 0.75};
    std::string png = encode_png(img);
    CHECK(png.compare(0, 8, std::string("\x89PNG\r\n\x1a\n", 8)) == 0);
    CHECK(png.find("IHDR") == 12);
    CHECK(png.find("IDAT") != std::string::npos);
    CHECK(png.compare(png.size() - 8, 4, "IEND") == 0);
    // every chunk's CRC must verify
    size_t pos = 8;
    int chunks = 0;
    while (pos < png.size()) {
        uint32_t len = (uint8_t(png[pos]) << 24) | (uint8_t(png[pos + 1]) << 16) |
                       (uint8_t(png[pos + 2]) << 8) | uint8_t(png[pos + 3]);
        uint32_t stored = (uint8_t(png[pos + 8 + len]) << 24) | (uint8_t(png[pos + 9 + len]) << 16) |
                          (uint8_t(png[pos + 10 + len]) << 8) | uint8_t(png[pos + 11 + len]);
        uint32_t actual = crc32(reinterpret_cast<const uint8_t*>(png.data()) + pos + 4, len + 4);
        CHECK_EQ(stored, actual);
        pos += 12 + len;
        ++chunks;
    }
    CHECK_EQ(chunks, 3);
}

TEST(png_splits_large_images_into_multiple_stored_blocks) {
    Image img(200, 150);  // 90k raw bytes > one 65535 block
    std::string png = encode_png(img);
    CHECK(png.size() > 90000);
    CHECK(png.size() < 90300);
}

TEST(write_file_reports_failure) {
    CHECK(!write_file("/nonexistent-dir/for/prism/test.ppm", "x"));
}

TEST(image_stats) {
    Image img(2, 2);
    img.at(0, 0) = {1, 1, 1};
    img.at(1, 0) = {3, 3, 3};
    ImageStats st = img.stats();
    CHECK_NEAR(st.mean_luminance, 1.0, 1e-9);
    CHECK_NEAR(st.max_luminance, 3.0, 1e-9);
    CHECK_EQ(st.non_finite, size_t(0));
    img.at(1, 1) = {std::nan(""), 0, 0};
    img.at(0, 1) = {INFINITY, 0, 0};
    CHECK_EQ(img.stats().non_finite, size_t(2));
    CHECK_EQ(Image().stats().non_finite, size_t(0));
}
