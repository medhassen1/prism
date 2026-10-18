#pragma once
#include <memory>

#include "hittable.h"
#include "rng.h"
#include "texture.h"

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

    /// True for matte surfaces that scatter light in every direction. Only these gain from
    /// explicit light sampling; mirrors and glass do not.
    virtual bool is_diffuse() const { return false; }
    /// Surface colour of a diffuse material at the hit; used when sampling lights directly.
    virtual Color diffuse_albedo(const HitRecord& rec) const {
        (void)rec;
        return {0, 0, 0};
    }
    /// True for emissive materials that the path tracer samples explicitly (`light` shapes), so
    /// that hitting them by chance after a diffuse bounce must not count their emission twice.
    virtual bool is_sampled_light() const { return false; }
};

class Lambertian : public Material {
public:
    explicit Lambertian(const Color& albedo) : albedo_(std::make_shared<SolidColor>(albedo)) {}
    explicit Lambertian(std::shared_ptr<Texture> albedo) : albedo_(std::move(albedo)) {}
    bool scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                 Rng& rng) const override;
    bool is_diffuse() const override { return true; }
    Color diffuse_albedo(const HitRecord& rec) const override { return albedo_->value(rec.u, rec.v, rec.p); }
    const Texture& texture() const { return *albedo_; }

private:
    std::shared_ptr<Texture> albedo_;
};

class Metal : public Material {
public:
    Metal(const Color& albedo, double fuzz)
        : albedo_(std::make_shared<SolidColor>(albedo)), fuzz_(fuzz < 1 ? (fuzz < 0 ? 0 : fuzz) : 1) {}
    Metal(std::shared_ptr<Texture> albedo, double fuzz)
        : albedo_(std::move(albedo)), fuzz_(fuzz < 1 ? (fuzz < 0 ? 0 : fuzz) : 1) {}
    bool scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                 Rng& rng) const override;
    double fuzz() const { return fuzz_; }

private:
    std::shared_ptr<Texture> albedo_;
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
    /// `sampled` marks surfaces registered as explicit lights (see Scene lights).
    explicit Emissive(const Color& radiance, bool sampled = false)
        : radiance_(std::make_shared<SolidColor>(radiance)), sampled_(sampled) {}
    explicit Emissive(std::shared_ptr<Texture> radiance, bool sampled = false)
        : radiance_(std::move(radiance)), sampled_(sampled) {}
    Color emitted(const HitRecord& rec) const override { return radiance_->value(rec.u, rec.v, rec.p); }
    bool is_sampled_light() const override { return sampled_; }

private:
    std::shared_ptr<Texture> radiance_;
    bool sampled_;
};

}  // namespace prism
