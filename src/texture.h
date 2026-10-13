#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "perlin.h"
#include "vec3.h"

namespace prism {

/// A colour that varies over a surface. `u`, `v` are the shape's surface coordinates and
/// `p` is the world-space hit point; each texture uses whichever it needs.
class Texture {
public:
    virtual ~Texture() = default;
    virtual Color value(double u, double v, const Point3& p) const = 0;
};

class SolidColor : public Texture {
public:
    explicit SolidColor(const Color& c) : color_(c) {}
    Color value(double, double, const Point3&) const override { return color_; }
    const Color& color() const { return color_; }

private:
    Color color_;
};

/// A 3D checkerboard: space is cut into unit cubes (scaled by `frequency`) and alternate cubes
/// use alternate colours. Because it follows the world-space hit point it looks the same on any
/// shape and does not move with an object's UV layout.
class CheckerTexture : public Texture {
public:
    CheckerTexture(double frequency, const Color& even, const Color& odd);
    Color value(double u, double v, const Point3& p) const override;

private:
    double frequency_;
    Color even_, odd_;
};

/// A checkerboard in surface coordinates: `columns` by `rows` cells per [0,1] square, repeating.
class UvCheckerTexture : public Texture {
public:
    UvCheckerTexture(int columns, int rows, const Color& even, const Color& odd);
    Color value(double u, double v, const Point3& p) const override;

private:
    int columns_, rows_;
    Color even_, odd_;
};

enum class NoiseStyle { kSmooth, kTurbulence, kMarble };

/// Blend between two colours using Perlin noise sampled at `scale * p`.
class NoiseTexture : public Texture {
public:
    NoiseTexture(NoiseStyle style, double scale, const Color& low, const Color& high);
    Color value(double u, double v, const Point3& p) const override;
    /// The scalar pattern in [0, 1] before colouring; also the height used for bump mapping.
    double pattern(const Point3& p) const;

private:
    NoiseStyle style_;
    double scale_;
    Color low_, high_;
    Perlin perlin_;
};

enum class WrapMode { kRepeat, kClamp };

/// An 8-bit RGB picture sampled bilinearly. Pixels are treated as gamma 2.0 encoded, the same
/// encoding the renderer writes, and converted to linear light on load. v = 0 is the bottom row.
class ImageTexture : public Texture {
public:
    ImageTexture(int width, int height, std::vector<uint8_t> rgb, WrapMode wrap = WrapMode::kRepeat);
    Color value(double u, double v, const Point3& p) const override;

    int width() const { return width_; }
    int height() const { return height_; }

    /// Load a binary PPM. Throws std::runtime_error with a readable message on failure.
    static std::shared_ptr<ImageTexture> from_ppm_file(const std::string& path, WrapMode wrap = WrapMode::kRepeat);

private:
    Color texel(int x, int y) const;

    int width_, height_;
    std::vector<Color> pixels_;
    WrapMode wrap_;
};

}  // namespace prism
