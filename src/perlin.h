#pragma once
#include <array>

#include "vec3.h"

namespace prism {

/// Gradient (Perlin) noise with a fixed, deterministic permutation table.
///
/// `noise` returns values in roughly [-1, 1] and is continuous with zero value at
/// integer lattice points. `turbulence` sums the absolute value of several octaves.
class Perlin {
public:
    Perlin();

    double noise(const Point3& p) const;
    double turbulence(const Point3& p, int octaves = 7) const;

private:
    static constexpr int kSize = 256;
    std::array<Vec3, kSize> gradients_;
    std::array<int, kSize> perm_x_, perm_y_, perm_z_;
};

}  // namespace prism
