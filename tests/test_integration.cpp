#include "harness.h"
#include "mesh.h"
#include "render.h"

using namespace prism;

static Image render_bundled(const char* name, int w, int spp) {
    Scene s = load_scene(std::string(PRISM_SOURCE_DIR) + "/scenes/" + name + ".scene");
    RenderSettings rs;
    rs.width = w;
    rs.samples = spp;
    rs.max_depth = 10;
    rs.seed = 7;
    return render(s, rs);
}

TEST(bundled_scenes_render_non_blank_and_not_saturated) {
    for (const char* n : {"spheres", "dof", "triangles", "gallery", "lights", "cornell", "textures", "lighting"}) {
        Image img = render_bundled(n, 48, 4);
        Color avg = img.average();
        double lum = luminance(avg);
        CHECK(lum > 0.005);
        CHECK(lum < 4.0);
        // some variation across the frame
        double lo = 1e9, hi = -1e9;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x) {
                double l = luminance(img.at(x, y));
                lo = std::min(lo, l);
                hi = std::max(hi, l);
            }
        CHECK(hi - lo > 0.05);
    }
}

TEST(sky_is_brighter_above_than_ground_below_in_open_scenes) {
    Image img = render_bundled("spheres", 64, 6);
    double top = 0, bottom = 0;
    for (int x = 0; x < img.width(); ++x) {
        top += luminance(img.at(x, 1));
        bottom += luminance(img.at(x, img.height() - 2));
    }
    CHECK(top > bottom);
    // The sky row is blue-dominant.
    Color sky = img.at(img.width() / 2, 0);
    CHECK(sky.z > sky.x);
}

TEST(more_samples_reduce_noise) {
    auto variance_of_means = [](int spp) {
        double sum = 0, sum2 = 0;
        const int runs = 8;
        for (int seed = 1; seed <= runs; ++seed) {
            Scene s = load_scene(std::string(PRISM_SOURCE_DIR) + "/scenes/cornell.scene");
            RenderSettings rs;
            rs.width = 12;
            rs.height = 12;
            rs.samples = spp;
            rs.max_depth = 6;
            rs.seed = static_cast<uint64_t>(seed);
            double l = luminance(render(s, rs).average());
            sum += l;
            sum2 += l * l;
        }
        double mean = sum / runs;
        return sum2 / runs - mean * mean;
    };
    CHECK(variance_of_means(64) < variance_of_means(2));
}

TEST(glass_sphere_lets_light_through) {
    Scene s = parse_scene(
        "background color 1 1 1\n"
        "camera from 0 0 4 at 0 0 0 fov 30\n"
        "material glass dielectric 1.5\n"
        "sphere 0 0 0 1 glass\n");
    RenderSettings rs;
    rs.width = 15;
    rs.height = 15;
    rs.samples = 16;
    Image img = render(s, rs);
    Color center = img.at(7, 7);
    CHECK(center.x > 0.5 && center.y > 0.5);  // clear glass over a white background stays bright
}

TEST(mirror_reflects_the_scene_behind_the_camera) {
    Scene s = parse_scene(
        "background color 0 0 0\n"
        "camera from 0 0 5 at 0 0 0 fov 20\n"
        "material mirror metal 1 1 1 0\n"
        "material red emissive 4 0 0\n"
        "sphere 0 0 0 1 mirror\n"
        "sphere 0 0 60 40 red\n");  // huge light behind the camera, visible only in the convex mirror
    RenderSettings rs;
    rs.width = 11;
    rs.height = 11;
    rs.samples = 4;
    Image img = render(s, rs);
    Color c = img.at(5, 5);
    CHECK(c.x > 3.0);
    CHECK(c.y < 0.01);
}

TEST(bvh_and_brute_force_render_identical_images) {
    for (const char* n : {"spheres", "triangles", "gallery", "cornell", "dof", "lights"}) {
        Scene fast = load_scene(std::string(PRISM_SOURCE_DIR) + "/scenes/" + n + ".scene");
        Scene slow = fast;
        slow.drop_accel();
        CHECK(fast.accel != nullptr || fast.world.size() < 2);
        CHECK(slow.accel == nullptr);
        RenderSettings rs;
        rs.width = 40;
        rs.height = 24;
        rs.samples = 3;
        rs.max_depth = 8;
        rs.seed = 5;
        Image a = render(fast, rs);
        Image b = render(slow, rs);
        double worst = 0;
        for (int y = 0; y < a.height(); ++y)
            for (int x = 0; x < a.width(); ++x) {
                Color d = a.at(x, y) - b.at(x, y);
                worst = std::max(worst, std::max({std::fabs(d.x), std::fabs(d.y), std::fabs(d.z)}));
            }
        CHECK_NEAR(worst, 0, 1e-9);
    }
}

TEST(mesh_scenes_render_the_same_with_and_without_bvhs) {
    for (const char* n : {"meshes", "models"}) {
        Scene fast = load_scene(std::string(PRISM_SOURCE_DIR) + "/scenes/" + n + ".scene");
        Scene slow = fast;
        slow.drop_accel();
        for (const auto& entry : slow.mesh_cache) {
            CHECK(!static_cast<Mesh*>(entry.second.get())->use_bvh());
        }
        RenderSettings rs;
        rs.width = 24;
        rs.height = 14;
        rs.samples = 1;
        rs.max_depth = 4;
        rs.seed = 3;
        Image a = render(fast, rs);
        Image b = render(slow, rs);
        double worst = 0;
        for (int y = 0; y < a.height(); ++y)
            for (int x = 0; x < a.width(); ++x) {
                Color d = a.at(x, y) - b.at(x, y);
                worst = std::max(worst, std::max({std::fabs(d.x), std::fabs(d.y), std::fabs(d.z)}));
            }
        CHECK_NEAR(worst, 0, 1e-9);
    }
}

TEST(mesh_scenes_render_visible_content) {
    for (const char* n : {"meshes", "models", "bvh_stress"}) {
        Image img = render_bundled(n, 40, 3);
        CHECK(luminance(img.average()) > 0.05);
        CHECK(img.stats().non_finite == 0);
    }
}
