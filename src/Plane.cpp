#include "Plane.hpp"

#include <cmath>

HitInfo Plane::intersectLocal(const Ray& ray) const {
    float denom = Vec3::dot(normal, ray.direction);

    HitInfo hit;
    if (std::fabs(denom) < 1e-6f) {
        return hit;
    }

    float t = (distance - Vec3::dot(normal, ray.origin)) / denom;
    if (t < 1e-4f) {
        return hit;
    }

    hit.hit = true;
    hit.t = t;
    hit.position = ray.origin + ray.direction * t;
    hit.normal = normal;
    hit.uv = {hit.position.x, hit.position.z, 0.0f};
    hit.color = color;
    hit.material = material;
    return hit;
}
