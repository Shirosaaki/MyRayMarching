#include "Sphere.hpp"

#include <cmath>

HitInfo Sphere::intersectLocal(const Ray& ray) const {
    Vec3 oc = ray.origin - center;
    float a = Vec3::dot(ray.direction, ray.direction);
    float b = 2.0f * Vec3::dot(oc, ray.direction);
    float c = Vec3::dot(oc, oc) - radius * radius;
    float discriminant = b * b - 4.0f * a * c;

    HitInfo hit;
    if (discriminant < 0.0f) {
        return hit;
    }

    float sqrtD = std::sqrt(discriminant);
    float t0 = (-b - sqrtD) / (2.0f * a);
    float t1 = (-b + sqrtD) / (2.0f * a);

    float t = t0;
    if (t < 1e-4f) {
        t = t1;
    }

    if (t < 1e-4f) {
        return hit;
    }

    hit.hit = true;
    hit.t = t;
    hit.position = ray.origin + ray.direction * t;
    hit.normal = (hit.position - center).normalized();
    Vec3 n = hit.normal;
    float u = 0.5f + std::atan2(n.z, n.x) / (2.0f * static_cast<float>(M_PI));
    float v = 0.5f - std::asin(n.y) / static_cast<float>(M_PI);
    hit.uv = {u, v, 0.0f};
    hit.color = color;
    hit.material = material;
    return hit;
}

AABB Sphere::boundsLocal() const {
    return AABB::fromCenterRadius(center, radius);
}
