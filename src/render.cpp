#include "render.h"

#include <algorithm>
#include <cmath>

namespace prism {

Color ray_color(const Ray& r, const Scene& scene, int depth, Rng& rng) {
    if (depth <= 0) return {0, 0, 0};

    HitRecord rec;
    // A small epsilon avoids "shadow acne" from self-intersection.
    if (!scene.world.hit(r, Interval(0.001, kInfinity), rec)) {
        return scene.background.sample(r.direction);
    }

    Color emitted = rec.material->emitted(rec);
    Ray scattered;
    Color attenuation;
    if (!rec.material->scatter(r, rec, attenuation, scattered, rng)) return emitted;
    return emitted + attenuation * ray_color(scattered, scene, depth - 1, rng);
}

Image render(const Scene& scene, const RenderSettings& settings,
             const std::function<void(int, int)>& progress) {
    const int w = std::max(1, settings.width);
    int h = settings.height;
    if (h <= 0) {
        double aspect = scene.width > 0 && scene.height > 0
                            ? static_cast<double>(scene.width) / scene.height
                            : 16.0 / 9.0;
        h = std::max(1, static_cast<int>(w / aspect));
    }
    const int spp = std::max(1, settings.samples);

    Camera cam(scene.camera, static_cast<double>(w) / h);
    Image img(w, h);
    Rng rng(settings.seed);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            Color sum{0, 0, 0};
            for (int s = 0; s < spp; ++s) {
                double u = (x + rng.uniform()) / w;
                double v = 1.0 - (y + rng.uniform()) / h;
                sum += ray_color(cam.get_ray(u, v, rng), scene, settings.max_depth, rng);
            }
            img.at(x, y) = sum / spp;
        }
        if (progress) progress(y + 1, h);
    }
    return img;
}

RenderSettings resolve_settings(const Scene& scene, const RenderSettings& requested,
                                bool width_given, bool samples_given, bool depth_given) {
    RenderSettings out = requested;
    if (!width_given && scene.width > 0) {
        out.width = scene.width;
        out.height = scene.height;
    }
    if (!samples_given && scene.samples > 0) out.samples = scene.samples;
    if (!depth_given && scene.max_depth > 0) out.max_depth = scene.max_depth;
    return out;
}

}  // namespace prism
