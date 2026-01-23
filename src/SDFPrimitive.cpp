#include "SDFPrimitive.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

float sdTorus(const Vec3& p, float major, float minor) {
    Vec3 q{std::sqrt(p.x * p.x + p.z * p.z) - major, p.y, 0.0f};
    return std::sqrt(q.x * q.x + q.y * q.y) - minor;
}

float sdTanglecube(const Vec3& p, float scale) {
    Vec3 q = p / scale;
    float x2 = q.x * q.x;
    float y2 = q.y * q.y;
    float z2 = q.z * q.z;
    float f = q.x * q.x * x2 + q.y * q.y * y2 + q.z * q.z * z2 - 5.0f * (x2 + y2 + z2) + 11.8f;
    return f * scale * 0.1f;
}

float sdMobius(const Vec3& p, float radius, float thickness) {
    float a = std::atan2(p.z, p.x);
    float r = std::sqrt(p.x * p.x + p.z * p.z) - radius;
    float ca = std::cos(a * 0.5f);
    float sa = std::sin(a * 0.5f);
    float nx = r * ca + p.y * sa;
    float ny = -r * sa + p.y * ca;
    return std::sqrt(nx * nx + ny * ny) - thickness;
}

float sdMandelbulb(const Vec3& p, int iterations, float power, float& outDeriv) {
    Vec3 z = p;
    float dr = 1.0f;
    float r = 0.0f;
    for (int i = 0; i < iterations; ++i) {
        r = z.length();
        if (r > 2.0f) break;
        float theta = std::acos(z.z / r);
        float phi = std::atan2(z.y, z.x);
        dr = std::pow(r, power - 1.0f) * power * dr + 1.0f;

        float zr = std::pow(r, power);
        theta *= power;
        phi *= power;
        z = Vec3{
            zr * std::sin(theta) * std::cos(phi),
            zr * std::sin(theta) * std::sin(phi),
            zr * std::cos(theta)
        } + p;
    }
    outDeriv = dr;
    return 0.5f * std::log(r) * r / dr;
}

} // namespace

float SDFPrimitive::sdf(const Vec3& p) const {
    switch (type) {
        case SDFType::Torus:
            return sdTorus(p, params.x, params.y);
        case SDFType::Tanglecube:
            return sdTanglecube(p, params.x);
        case SDFType::Mobius:
            return sdMobius(p, params.x, params.y);
        case SDFType::Mandelbulb: {
            float dr = 1.0f;
            float power = std::max(2.0f, params.x);
            return sdMandelbulb(p, iterations, power, dr);
        }
    }
    return 1.0f;
}

Vec3 SDFPrimitive::sdfNormal(const Vec3& p) const {
    const float eps = 1e-3f;
    float dx = sdf(p + Vec3{eps, 0.0f, 0.0f}) - sdf(p - Vec3{eps, 0.0f, 0.0f});
    float dy = sdf(p + Vec3{0.0f, eps, 0.0f}) - sdf(p - Vec3{0.0f, eps, 0.0f});
    float dz = sdf(p + Vec3{0.0f, 0.0f, eps}) - sdf(p - Vec3{0.0f, 0.0f, eps});
    return Vec3{dx, dy, dz}.normalized();
}

HitInfo SDFPrimitive::intersectLocal(const Ray& ray) const {
    const int maxSteps = 128;
    const float maxDist = 2000.0f;
    const float eps = 1e-3f;

    float t = 0.0f;
    for (int i = 0; i < maxSteps; ++i) {
        Vec3 p = ray.origin + ray.direction * t;
        float d = sdf(p);
        if (std::fabs(d) < eps) {
            HitInfo hit;
            hit.hit = true;
            hit.t = t;
            hit.position = p;
            hit.normal = sdfNormal(p);
            Vec3 n = hit.normal;
            float u = 0.5f + std::atan2(n.z, n.x) / (2.0f * static_cast<float>(M_PI));
            float v = 0.5f - std::asin(n.y) / static_cast<float>(M_PI);
            hit.uv = {u, v, 0.0f};
            hit.color = color;
            hit.material = material;
            return hit;
        }
        t += std::max(std::fabs(d), eps);
        if (t > maxDist) break;
    }

    return {};
}

AABB SDFPrimitive::boundsLocal() const {
    float bound = std::max(1.0f, params.x + params.y + 1.0f);
    return {Vec3{-bound, -bound, -bound}, Vec3{bound, bound, bound}};
}
