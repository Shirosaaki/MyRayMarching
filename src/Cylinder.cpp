#include "Cylinder.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "Math.hpp"

namespace {

bool solveQuadratic(float a, float b, float c, float& t0, float& t1) {
    float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f) return false;
    float sqrtD = std::sqrt(disc);
    float q = (b < 0.0f) ? -0.5f * (b - sqrtD) : -0.5f * (b + sqrtD);
    t0 = q / a;
    t1 = c / q;
    if (t0 > t1) std::swap(t0, t1);
    return true;
}

} // namespace

HitInfo Cylinder::intersectLocal(const Ray& ray) const {
    const Ray& local = ray;

    HitInfo best;
    best.t = std::numeric_limits<float>::max();

    float a = local.direction.x * local.direction.x + local.direction.z * local.direction.z;
    float b = 2.0f * (local.origin.x * local.direction.x + local.origin.z * local.direction.z);
    float c = local.origin.x * local.origin.x + local.origin.z * local.origin.z - radius * radius;

    if (std::fabs(a) > 1e-6f) {
        float t0, t1;
        if (solveQuadratic(a, b, c, t0, t1)) {
            for (float t : {t0, t1}) {
                if (t < 1e-4f) continue;
                float y = local.origin.y + t * local.direction.y;
                if (y < 0.0f || y > height) continue;
                if (t < best.t) {
                    best.hit = true;
                    best.t = t;
                    best.position = local.origin + local.direction * t;
                    best.normal = Vec3{best.position.x, 0.0f, best.position.z}.normalized();
                    float u = 0.5f + std::atan2(best.position.z, best.position.x) / (2.0f * static_cast<float>(M_PI));
                    float v = best.position.y / height;
                    best.uv = {u, v, 0.0f};
                }
            }
        }
    }

    if (std::fabs(local.direction.y) > 1e-6f) {
        float tBase = (0.0f - local.origin.y) / local.direction.y;
        if (tBase > 1e-4f) {
            Vec3 p = local.origin + local.direction * tBase;
            if ((p.x * p.x + p.z * p.z) <= radius * radius && tBase < best.t) {
                best.hit = true;
                best.t = tBase;
                best.position = p;
                best.normal = {0.0f, -1.0f, 0.0f};
                best.uv = {0.5f + p.x / (2.0f * radius), 0.5f + p.z / (2.0f * radius), 0.0f};
            }
        }
        float tTop = (height - local.origin.y) / local.direction.y;
        if (tTop > 1e-4f) {
            Vec3 p = local.origin + local.direction * tTop;
            if ((p.x * p.x + p.z * p.z) <= radius * radius && tTop < best.t) {
                best.hit = true;
                best.t = tTop;
                best.position = p;
                best.normal = {0.0f, 1.0f, 0.0f};
                best.uv = {0.5f + p.x / (2.0f * radius), 0.5f + p.z / (2.0f * radius), 0.0f};
            }
        }
    }

    best.color = color;
    best.material = material;
    return best;
}

AABB Cylinder::boundsLocal() const {
    return {Vec3{-radius, 0.0f, -radius}, Vec3{radius, height, radius}};
}
