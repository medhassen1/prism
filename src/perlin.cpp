#include "perlin.h"

#include <cmath>
#include <numeric>
#include <utility>

#include "rng.h"

namespace prism {

namespace {

void shuffle(std::array<int, 256>& a, Rng& rng) {
    std::iota(a.begin(), a.end(), 0);
    for (int i = static_cast<int>(a.size()) - 1; i > 0; --i) {
        int j = static_cast<int>(rng.next_u64() % static_cast<uint64_t>(i + 1));
        std::swap(a[i], a[j]);
    }
}

}  // namespace

Perlin::Perlin() {
    Rng rng(0x5EED);  // fixed seed: textures look the same on every run
    for (auto& g : gradients_) g = rng.unit_vector();
    shuffle(perm_x_, rng);
    shuffle(perm_y_, rng);
    shuffle(perm_z_, rng);
}

double Perlin::noise(const Point3& p) const {
    const double fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const double u = p.x - fx, v = p.y - fy, w = p.z - fz;
    const int i = static_cast<int>(fx), j = static_cast<int>(fy), k = static_cast<int>(fz);

    // Hermite smoothing removes the visible grid from plain trilinear interpolation.
    const double uu = u * u * (3 - 2 * u), vv = v * v * (3 - 2 * v), ww = w * w * (3 - 2 * w);

    double acc = 0;
    for (int di = 0; di < 2; ++di)
        for (int dj = 0; dj < 2; ++dj)
            for (int dk = 0; dk < 2; ++dk) {
                const int idx = perm_x_[(i + di) & 255] ^ perm_y_[(j + dj) & 255] ^ perm_z_[(k + dk) & 255];
                const Vec3 weight{u - di, v - dj, w - dk};
                acc += (di * uu + (1 - di) * (1 - uu)) * (dj * vv + (1 - dj) * (1 - vv)) *
                       (dk * ww + (1 - dk) * (1 - ww)) * dot(gradients_[idx], weight);
            }
    return acc;
}

double Perlin::turbulence(const Point3& p, int octaves) const {
    double sum = 0, weight = 1;
    Point3 q = p;
    for (int i = 0; i < octaves; ++i) {
        sum += weight * noise(q);
        weight *= 0.5;
        q = q * 2;
    }
    return std::fabs(sum);
}

}  // namespace prism
