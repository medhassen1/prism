#include "harness.h"
#include "render.h"

using namespace prism;

namespace {

Scene lit_scene() {
    return parse_scene(
        "camera from 0 1.5 5 at 0 0.5 0 fov 40\n"
        "material grey lambertian 0.6 0.6 0.6\n"
        "material gold metal 0.9 0.7 0.3 0.1\n"
        "material glass dielectric 1.5\n"
        "plane 0 0 0 0 1 0 grey\n"
        "sphere -1 0.5 0 0.5 gold\n"
        "sphere 1 0.5 0 0.5 glass\n"
        "light area -1 3 -1 2 0 0 0 0 2 5 5 5\n");
}

RenderSettings small(int threads) {
    RenderSettings rs;
    rs.width = 37;  // deliberately not a multiple of the tile size
    rs.height = 23;
    rs.samples = 6;
    rs.max_depth = 6;
    rs.seed = 11;
    rs.tile = 8;
    rs.threads = threads;
    return rs;
}

}  // namespace

TEST(image_is_identical_for_any_thread_count) {
    Scene s = lit_scene();
    auto ref = render(s, small(1)).to_rgb8();
    CHECK(render(s, small(2)).to_rgb8() == ref);
    CHECK(render(s, small(4)).to_rgb8() == ref);
    CHECK(render(s, small(7)).to_rgb8() == ref);
    CHECK(render(s, small(0)).to_rgb8() == ref);  // 0 = hardware concurrency
}

TEST(floating_point_values_are_bit_identical_across_thread_counts) {
    Scene s = lit_scene();
    Image a = render(s, small(1));
    Image b = render(s, small(3));
    bool same = true;
    for (int y = 0; y < a.height(); ++y)
        for (int x = 0; x < a.width(); ++x)
            if (a.at(x, y).x != b.at(x, y).x || a.at(x, y).y != b.at(x, y).y || a.at(x, y).z != b.at(x, y).z) same = false;
    CHECK(same);
}

TEST(tile_size_does_not_change_noise_statistics_only_the_streams) {
    Scene s = lit_scene();
    RenderSettings a = small(1), b = small(1);
    a.tile = 8;
    b.tile = 16;
    a.samples = b.samples = 40;
    double ma = luminance(render(s, a).average());
    double mb = luminance(render(s, b).average());
    CHECK_NEAR(ma, mb, ma * 0.05);
}

TEST(progress_counts_every_tile_once_across_threads) {
    Scene s = lit_scene();
    RenderSettings rs = small(4);
    int calls = 0, last = 0, total = 0;
    render(s, rs, [&](int done, int t) {
        ++calls;
        last = done;
        total = t;
    });
    CHECK_EQ(total, 5 * 3);  // ceil(37/8) x ceil(23/8)
    CHECK_EQ(calls, total);
    CHECK_EQ(last, total);
}

TEST(more_threads_than_tiles_is_fine) {
    Scene s = lit_scene();
    RenderSettings rs = small(64);
    rs.width = 6;
    rs.height = 6;
    rs.tile = 16;
    Image img = render(s, rs);
    CHECK_EQ(img.width(), 6);
    CHECK(luminance(img.average()) > 0.0);
}

TEST(passes_accumulate_to_the_same_average_as_one_pass) {
    Scene s = lit_scene();
    RenderSettings one = small(2), many = small(2);
    one.samples = many.samples = 12;
    many.pass_samples = 4;
    // Streams differ per pass, so the images are not equal, but the estimates agree.
    RenderResult a = render_passes(s, one);
    RenderResult b = render_passes(s, many);
    CHECK_EQ(a.passes, 1);
    CHECK_EQ(b.passes, 3);
    CHECK_EQ(b.samples, 12);
    CHECK(!b.stopped_early);
    double la = luminance(a.image.average()), lb = luminance(b.image.average());
    CHECK_NEAR(la, lb, la * 0.08);
}

TEST(pass_callback_sees_each_pass_and_can_stop_early) {
    Scene s = lit_scene();
    RenderSettings rs = small(2);
    rs.samples = 12;
    rs.pass_samples = 3;
    std::vector<int> seen;
    RenderResult r = render_passes(s, rs, [&](const Image& img, int done, int pass) {
        CHECK_EQ(img.width(), 37);
        seen.push_back(done);
        return pass < 1;  // stop after the second pass
    });
    CHECK_EQ(seen.size(), size_t(2));
    CHECK_EQ(seen[0], 3);
    CHECK_EQ(seen[1], 6);
    CHECK_EQ(r.samples, 6);
    CHECK(r.stopped_early);
}

TEST(uneven_last_pass_takes_the_remaining_samples) {
    Scene s = lit_scene();
    RenderSettings rs = small(1);
    rs.samples = 10;
    rs.pass_samples = 4;
    RenderResult r = render_passes(s, rs);
    CHECK_EQ(r.passes, 3);
    CHECK_EQ(r.samples, 10);
}

TEST(time_limit_stops_after_a_pass_that_overruns) {
    Scene s = lit_scene();
    RenderSettings rs = small(1);
    rs.width = 96;
    rs.height = 54;
    rs.samples = 100000;  // would take far too long
    rs.time_limit = 0.15;
    RenderResult r = render_passes(s, rs);
    CHECK(r.stopped_early);
    CHECK(r.samples >= 1 && r.samples < 100000);
    CHECK(r.seconds < 5.0);
}

TEST(a_time_limit_never_cuts_the_first_pass) {
    Scene s = lit_scene();
    RenderSettings rs = small(1);
    rs.time_limit = 1e-9;
    RenderResult r = render_passes(s, rs);
    CHECK(r.samples >= 1);
    CHECK(luminance(r.image.average()) > 0.0);
}
