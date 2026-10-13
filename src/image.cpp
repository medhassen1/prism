#include "image.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>

namespace prism {

std::vector<uint8_t> Image::to_rgb8(ToneMap mode) const {
    std::vector<uint8_t> out;
    out.reserve(pixels_.size() * 3);
    for (const Color& c : pixels_) {
        Rgb8 p = encode(c, mode);
        out.push_back(p.r);
        out.push_back(p.g);
        out.push_back(p.b);
    }
    return out;
}

Color Image::average() const {
    if (pixels_.empty()) return {0, 0, 0};
    Color sum{0, 0, 0};
    for (const Color& c : pixels_) sum += c;
    return sum / static_cast<double>(pixels_.size());
}

ImageStats Image::stats() const {
    ImageStats st;
    if (pixels_.empty()) return st;
    double sum = 0;
    for (const Color& c : pixels_) {
        if (!std::isfinite(c.x) || !std::isfinite(c.y) || !std::isfinite(c.z)) {
            ++st.non_finite;
            continue;
        }
        double l = luminance(c);
        sum += l;
        st.max_luminance = std::max(st.max_luminance, l);
    }
    st.mean_luminance = sum / static_cast<double>(pixels_.size());
    return st;
}

std::string encode_ppm(const Image& img, ToneMap mode) {
    std::ostringstream header;
    header << "P6\n" << img.width() << " " << img.height() << "\n255\n";
    std::string out = header.str();
    auto rgb = img.to_rgb8(mode);
    out.append(reinterpret_cast<const char*>(rgb.data()), rgb.size());
    return out;
}

bool decode_ppm(const std::string& bytes, int& width, int& height, std::vector<uint8_t>& rgb) {
    std::istringstream in(bytes);
    std::string magic;
    int maxval = 0;
    if (!(in >> magic >> width >> height >> maxval)) return false;
    if (magic != "P6" || width <= 0 || height <= 0 || maxval != 255) return false;
    in.get();  // single whitespace byte after the header
    size_t n = static_cast<size_t>(width) * height * 3;
    rgb.resize(n);
    in.read(reinterpret_cast<char*>(rgb.data()), static_cast<std::streamsize>(n));
    return static_cast<size_t>(in.gcount()) == n;
}

bool write_file(const std::string& path, const std::string& bytes) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(f);
}

uint64_t fnv1a64(const std::vector<uint8_t>& bytes) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (uint8_t b : bytes) {
        h ^= b;
        h *= 0x100000001b3ull;
    }
    return h;
}

}  // namespace prism
