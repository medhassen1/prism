#include "render.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <thread>
#include <vector>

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

Color ray_color(const Ray& r, const Scene& scene, int depth, Rng& rng, Aov* aov) {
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
            Color sky = scene.background.sample(ray.direction);
            radiance += throughput * sky;
            if (aov && bounce == 0) {
                aov->albedo = sky;
                aov->normal = {0, 0, 0};
                aov->depth = kMissDepth;
            }
            break;
        }
        const Material& mat = *rec.material;
        if (count_sampled_emission || !mat.is_sampled_light()) radiance += throughput * mat.emitted(rec);

        Color attenuation;
        Ray scattered;
        const bool scatters = mat.scatter(ray, rec, attenuation, scattered, rng);
        if (aov && bounce == 0) {
            aov->albedo = mat.is_diffuse() ? mat.diffuse_albedo(rec) : (scatters ? attenuation : Color(1, 1, 1));
            aov->normal = rec.normal;
            aov->depth = rec.t * ray.direction.length();
        }
        if (!scatters) break;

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

namespace {

/// A well-mixed 64-bit value from a seed and two counters (splitmix64 finaliser).
uint64_t mix_seed(uint64_t seed, uint64_t a, uint64_t b) {
    uint64_t z = seed + 0x9e3779b97f4a7c15ull * (a + 1) + 0xbf58476d1ce4e5b9ull * (b + 1);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

struct Tile {
    int x0, y0, x1, y1;  // half-open pixel ranges
};

std::vector<Tile> make_tiles(int w, int h, int size) {
    size = std::max(1, size);
    std::vector<Tile> tiles;
    for (int y = 0; y < h; y += size)
        for (int x = 0; x < w; x += size) tiles.push_back({x, y, std::min(w, x + size), std::min(h, y + size)});
    return tiles;
}

int worker_count(int requested, size_t tiles) {
    int n = requested > 0 ? requested : static_cast<int>(std::thread::hardware_concurrency());
    if (n < 1) n = 1;
    return static_cast<int>(std::min<size_t>(static_cast<size_t>(n), std::max<size_t>(1, tiles)));
}

}  // namespace

int resolved_height(const Scene& scene, const RenderSettings& settings) {
    if (settings.height > 0) return settings.height;
    double aspect = scene.width > 0 && scene.height > 0 ? static_cast<double>(scene.width) / scene.height : 16.0 / 9.0;
    return std::max(1, static_cast<int>(std::max(1, settings.width) / aspect));
}

RenderResult render_passes(const Scene& scene, const RenderSettings& settings, const PassCallback& on_pass,
                           const ProgressCallback& progress) {
    const auto started = std::chrono::steady_clock::now();
    const int w = std::max(1, settings.width);
    const int h = resolved_height(scene, settings);
    const int total_spp = std::max(1, settings.samples);
    int pass_spp = settings.pass_samples > 0 ? settings.pass_samples : (settings.time_limit > 0 ? 1 : total_spp);
    pass_spp = std::min(pass_spp, total_spp);
    const int pass_count = (total_spp + pass_spp - 1) / pass_spp;

    Camera cam(scene.camera, static_cast<double>(w) / h);
    const std::vector<Tile> tiles = make_tiles(w, h, settings.tile);
    const int workers = worker_count(settings.threads, tiles.size());

    const size_t pixels = static_cast<size_t>(w) * h;
    std::vector<Color> sum(pixels, Color{0, 0, 0});
    AovBuffers aov_sum;
    if (settings.collect_aov) aov_sum = AovBuffers(w, h);

    RenderResult result;
    result.image = Image(w, h);
    int samples_done = 0;
    int tiles_done = 0;
    const int tiles_total = static_cast<int>(tiles.size()) * pass_count;
    std::mutex progress_mutex;

    for (int pass = 0; pass < pass_count; ++pass) {
        const int n = std::min(pass_spp, total_spp - samples_done);
        std::atomic<size_t> next{0};
        auto work = [&]() {
            for (;;) {
                size_t ti = next.fetch_add(1);
                if (ti >= tiles.size()) return;
                const Tile& t = tiles[ti];
                Rng rng(mix_seed(settings.seed, static_cast<uint64_t>(pass), ti));
                for (int y = t.y0; y < t.y1; ++y) {
                    for (int x = t.x0; x < t.x1; ++x) {
                        const size_t idx = static_cast<size_t>(y) * w + x;
                        Color acc{0, 0, 0};
                        Aov first;
                        for (int s = 0; s < n; ++s) {
                            double u = (x + rng.uniform()) / w;
                            double v = 1.0 - (y + rng.uniform()) / h;
                            acc += ray_color(cam.get_ray(u, v, rng), scene, settings.max_depth, rng,
                                             settings.collect_aov ? &first : nullptr);
                            if (settings.collect_aov) {
                                aov_sum.albedo[idx] += first.albedo;
                                aov_sum.normal[idx] += first.normal;
                                aov_sum.depth[idx] += first.depth;
                            }
                        }
                        sum[idx] += acc;
                    }
                }
                if (progress) {
                    std::lock_guard<std::mutex> lock(progress_mutex);
                    progress(++tiles_done, tiles_total);
                }
            }
        };
        if (workers == 1) {
            work();
        } else {
            std::vector<std::thread> pool;
            for (int i = 0; i < workers; ++i) pool.emplace_back(work);
            for (auto& th : pool) th.join();
        }
        samples_done += n;
        ++result.passes;

        const double inv = 1.0 / samples_done;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) result.image.at(x, y) = sum[static_cast<size_t>(y) * w + x] * inv;

        const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        const bool more = pass + 1 < pass_count;
        bool keep_going = true;
        if (on_pass) keep_going = on_pass(result.image, samples_done, pass);
        if (more && (!keep_going || (settings.time_limit > 0 && elapsed >= settings.time_limit))) {
            result.stopped_early = true;
            break;
        }
    }

    result.samples = samples_done;
    if (settings.collect_aov) {
        result.aov = AovBuffers(w, h);
        const double inv = 1.0 / samples_done;
        for (size_t i = 0; i < pixels; ++i) {
            result.aov.albedo[i] = aov_sum.albedo[i] * inv;
            result.aov.normal[i] = aov_sum.normal[i] * inv;
            result.aov.depth[i] = aov_sum.depth[i] * inv;
        }
    }
    result.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    return result;
}

Image render(const Scene& scene, const RenderSettings& settings, const ProgressCallback& progress) {
    return render_passes(scene, settings, nullptr, progress).image;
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
