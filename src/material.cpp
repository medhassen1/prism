#include "material.h"

#include <cmath>

namespace prism {

bool Lambertian::scatter(const Ray&, const HitRecord& rec, Color& attenuation, Ray& scattered,
                         Rng& rng) const {
    Vec3 dir = rec.normal + rng.unit_vector();
    if (dir.near_zero()) dir = rec.normal;  // degenerate sample opposite the normal
    scattered = Ray(rec.p, dir);
    attenuation = albedo_->value(rec.u, rec.v, rec.p);
    return true;
}

bool Metal::scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                    Rng& rng) const {
    Vec3 reflected = unit(reflect(in.direction, rec.normal)) + fuzz_ * rng.unit_vector();
    scattered = Ray(rec.p, reflected);
    attenuation = albedo_->value(rec.u, rec.v, rec.p);
    return dot(scattered.direction, rec.normal) > 0;
}

double Dielectric::reflectance(double cosine, double ior) {
    double r0 = (1 - ior) / (1 + ior);
    r0 = r0 * r0;
    return r0 + (1 - r0) * std::pow(1 - cosine, 5);
}

bool Dielectric::scatter(const Ray& in, const HitRecord& rec, Color& attenuation, Ray& scattered,
                         Rng& rng) const {
    attenuation = Color(1, 1, 1);
    double ratio = rec.front_face ? 1.0 / ior_ : ior_;
    Vec3 u = unit(in.direction);
    double cos_theta = std::fmin(dot(-u, rec.normal), 1.0);
    double sin_theta = std::sqrt(1.0 - cos_theta * cos_theta);
    bool cannot_refract = ratio * sin_theta > 1.0;
    Vec3 dir = (cannot_refract || reflectance(cos_theta, ratio) > rng.uniform())
                   ? reflect(u, rec.normal)
                   : refract(u, rec.normal, ratio);
    scattered = Ray(rec.p, dir);
    return true;
}

}  // namespace prism
