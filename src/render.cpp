#include "render.h"

#include <algorithm>
#include <cmath>

namespace prism {

namespace {

/// Bounces before Russian roulette may end a path.
constexpr int kRouletteStart = 3;

/// Light reaching a diffuse surface point straight from one randomly chosen explicit light.
/// Estimates the integral with a single shadow ray and scales by the number of lights.
Color direct_lighting(const Scene& scene, const HitRecord& rec, Rng& rng) {
    if (scene.lights.empty()) return {0, 0, 0};
    size_t pick = std::min(scene.lights.size() - 1, static_cast<size_t>(rng.uniform() * scene.lights.size()));
    LightSample ls;
    if (!scene.lights[pick]->sample(rec.p, rng, ls)) return {0, 0, 0};
    double cos_theta = dot(rec.normal, ls.to_light);
    if (cos_theta <= 0) return {0, 0, 0};
    if (scene.occluded(rec.p, ls.to_light, ls.distance)) return {0, 0, 0};
    Color brdf = rec.material->diffuse_albedo(rec) / kPi;  // Lambertian: albedo / pi
    return brdf * ls.radiance * (cos_theta * static_cast<double>(scene.lights.size()));
}

}  // namespace

Color ray_color(const Ray& r, const Scene& scene, int depth, Rng& rng) {
    Color radiance{0, 0, 0};
    Color throughput{1, 1, 1};
    Ray ray = r;
    // Emission from lights that are also sampled explicitly is skipped right after a diffuse
    // bounce, because direct_lighting() already accounted for it there.
    bool count_sampled_emission = true;

    for (int bounce = 0; bounce < depth; ++bounce) {
        HitRecord rec;
        // A small epsilon avoids "shadow acne" from self-intersection.
        if (!scene.hit(ray, Interval(0.001, kInfinity), rec)) {
            radiance += throughput * scene.background.sample(ray.direction);
            break;
        }
        const Material& mat = *rec.material;
        if (count_sampled_emission || !mat.is_sampled_light()) radiance += throughput * mat.emitted(rec);

        Color attenuation;
        Ray scattered;
        if (!mat.scatter(ray, rec, attenuation, scattered, rng)) break;

        const bool diffuse = mat.is_diffuse();
        if (diffuse) radiance += throughput * direct_lighting(scene, rec, rng);
        count_sampled_emission = !diffuse;
        throughput = throughput * attenuation;

        if (bounce >= kRouletteStart) {
            // Survive with probability tied to how much light the path still carries, and
            // boost survivors so the estimate stays unbiased.
            double survive = std::clamp(std::max({throughput.x, throughput.y, throughput.z}), 0.05, 0.95);
            if (rng.uniform() > survive) break;
            throughput = throughput / survive;
        }
        ray = scattered;
    }
    return radiance;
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
