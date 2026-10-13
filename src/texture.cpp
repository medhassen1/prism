#include "texture.h"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "image.h"

namespace prism {

CheckerTexture::CheckerTexture(double frequency, const Color& even, const Color& odd)
    : frequency_(frequency > 0 ? frequency : 1), even_(even), odd_(odd) {}

Color CheckerTexture::value(double, double, const Point3& p) const {
    long long sum = static_cast<long long>(std::floor(p.x * frequency_)) + static_cast<long long>(std::floor(p.y * frequency_)) +
                    static_cast<long long>(std::floor(p.z * frequency_));
    return (sum & 1) == 0 ? even_ : odd_;
}

UvCheckerTexture::UvCheckerTexture(int columns, int rows, const Color& even, const Color& odd)
    : columns_(columns > 0 ? columns : 1), rows_(rows > 0 ? rows : 1), even_(even), odd_(odd) {}

Color UvCheckerTexture::value(double u, double v, const Point3&) const {
    long long cu = static_cast<long long>(std::floor(u * columns_));
    long long cv = static_cast<long long>(std::floor(v * rows_));
    return ((cu + cv) & 1) == 0 ? even_ : odd_;
}

NoiseTexture::NoiseTexture(NoiseStyle style, double scale, const Color& low, const Color& high)
    : style_(style), scale_(scale > 0 ? scale : 1), low_(low), high_(high) {}

double NoiseTexture::pattern(const Point3& p) const {
    Point3 q = p * scale_;
    switch (style_) {
        case NoiseStyle::kSmooth:
            return 0.5 * (1.0 + perlin_.noise(q));
        case NoiseStyle::kTurbulence:
            return std::fmin(1.0, perlin_.turbulence(q, 7));
        case NoiseStyle::kMarble:
            return 0.5 * (1.0 + std::sin(q.z + 10.0 * perlin_.turbulence(q, 7)));
    }
    return 0;
}

Color NoiseTexture::value(double, double, const Point3& p) const {
    double t = std::fmax(0.0, std::fmin(1.0, pattern(p)));
    return lerp(low_, high_, t);
}

ImageTexture::ImageTexture(int width, int height, std::vector<uint8_t> rgb, WrapMode wrap)
    : width_(width), height_(height), wrap_(wrap) {
    if (width <= 0 || height <= 0 || rgb.size() != static_cast<size_t>(width) * height * 3) {
        throw std::invalid_argument("image texture needs width * height * 3 bytes");
    }
    pixels_.reserve(static_cast<size_t>(width) * height);
    for (size_t i = 0; i < rgb.size(); i += 3) {
        auto lin = [](uint8_t b) {
            double g = b / 255.0;
            return g * g;  // undo the renderer's gamma 2.0
        };
        pixels_.push_back({lin(rgb[i]), lin(rgb[i + 1]), lin(rgb[i + 2])});
    }
}

Color ImageTexture::texel(int x, int y) const {
    if (wrap_ == WrapMode::kRepeat) {
        x = ((x % width_) + width_) % width_;
        y = ((y % height_) + height_) % height_;
    } else {
        x = x < 0 ? 0 : (x >= width_ ? width_ - 1 : x);
        y = y < 0 ? 0 : (y >= height_ ? height_ - 1 : y);
    }
    return pixels_[static_cast<size_t>(y) * width_ + x];
}

Color ImageTexture::value(double u, double v, const Point3&) const {
    // Texel centres sit at half-integers; flip v so the picture is upright.
    double fx = u * width_ - 0.5;
    double fy = (1.0 - v) * height_ - 0.5;
    int x0 = static_cast<int>(std::floor(fx)), y0 = static_cast<int>(std::floor(fy));
    double tx = fx - x0, ty = fy - y0;
    Color top = lerp(texel(x0, y0), texel(x0 + 1, y0), tx);
    Color bottom = lerp(texel(x0, y0 + 1), texel(x0 + 1, y0 + 1), tx);
    return lerp(top, bottom, ty);
}

std::shared_ptr<ImageTexture> ImageTexture::from_ppm_file(const std::string& path, WrapMode wrap) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open image '" + path + "'");
    std::stringstream ss;
    ss << f.rdbuf();
    int w = 0, h = 0;
    std::vector<uint8_t> rgb;
    if (!decode_ppm(ss.str(), w, h, rgb)) {
        throw std::runtime_error("'" + path + "' is not a binary P6 PPM image");
    }
    return std::make_shared<ImageTexture>(w, h, std::move(rgb), wrap);
}

}  // namespace prism
