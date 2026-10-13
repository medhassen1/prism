#pragma once
#include <cstdint>

#include "vec3.h"

namespace prism {

/// xoshiro256** seeded through splitmix64; small, fast and fully deterministic.
class Rng {
public:
    explicit Rng(uint64_t seed = 0x9E3779B97F4A7C15ull) {
        uint64_t z = seed;
        for (auto& s : state_) {
            z += 0x9E3779B97F4A7C15ull;
            uint64_t x = z;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
            s = x ^ (x >> 31);
        }
    }

    uint64_t next_u64() {
        const uint64_t result = rotl(state_[1] * 5, 7) * 9;
        const uint64_t t = state_[1] << 17;
        state_[2] ^= state_[0];
        state_[3] ^= state_[1];
        state_[1] ^= state_[2];
        state_[0] ^= state_[3];
        state_[2] ^= t;
        state_[3] = rotl(state_[3], 45);
        return result;
    }

    /// Uniform in [0, 1).
    double uniform() { return (next_u64() >> 11) * (1.0 / 9007199254740992.0); }
    double uniform(double lo, double hi) { return lo + (hi - lo) * uniform(); }

    Vec3 vec(double lo = 0, double hi = 1) { return {uniform(lo, hi), uniform(lo, hi), uniform(lo, hi)}; }

    Vec3 in_unit_sphere() {
        for (;;) {
            Vec3 p = vec(-1, 1);
            if (p.length_squared() < 1) return p;
        }
    }
    Vec3 unit_vector() { return unit(in_unit_sphere()); }
    Vec3 in_unit_disk() {
        for (;;) {
            Vec3 p{uniform(-1, 1), uniform(-1, 1), 0};
            if (p.length_squared() < 1) return p;
        }
    }
    Vec3 on_hemisphere(const Vec3& normal) {
        Vec3 v = unit_vector();
        return dot(v, normal) > 0 ? v : -v;
    }

private:
    static uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
    uint64_t state_[4];
};

}  // namespace prism
