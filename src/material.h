#pragma once
#include <memory>

#include "hittable.h"
#include "rng.h"

namespace prism {

class Material {
public:
    virtual ~Material() = default;

    /// Produce a scattered ray and its attenuation; false means the ray is absorbed.
    virtual bool scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                         Rng& rng) const {
        (void)in; (void)rec; (void)attenuation; (void)scattered; (void)rng;
        return false;
    }
    virtual Color emitted(const HitRecord& rec) const {
        (void)rec;
        return {0, 0, 0};
    }
};

class Lambertian : public Material {
public:
    explicit Lambertian(const Color& albedo) : albedo_(albedo) {}
    bool scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                 Rng& rng) const override;
    const Color& albedo() const { return albedo_; }

private:
    Color albedo_;
};

class Metal : public Material {
public:
    Metal(const Color& albedo, double fuzz) : albedo_(albedo), fuzz_(fuzz < 1 ? (fuzz < 0 ? 0 : fuzz) : 1) {}
    bool scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                 Rng& rng) const override;
    double fuzz() const { return fuzz_; }

private:
    Color albedo_;
    double fuzz_;
};

class Dielectric : public Material {
public:
    explicit Dielectric(double refraction_index) : ior_(refraction_index) {}
    bool scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                 Rng& rng) const override;
    /// Schlick's approximation of Fresnel reflectance.
    static double reflectance(double cosine, double ior);

private:
    double ior_;
};

class Emissive : public Material {
public:
    explicit Emissive(const Color& radiance) : radiance_(radiance) {}
    Color emitted(const HitRecord& rec) const override {
        (void)rec;
        return radiance_;
    }

private:
    Color radiance_;
};

}  // namespace prism
