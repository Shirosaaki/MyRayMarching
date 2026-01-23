#include "Triangle.hpp"

#include <algorithm>
#include <cmath>

HitInfo Triangle::intersectLocal(const Ray& ray) const {
    const float eps = 1e-6f;
    Vec3 e1 = v1.position - v0.position;
    Vec3 e2 = v2.position - v0.position;
    Vec3 pvec = Vec3::cross(ray.direction, e2);
    float det = Vec3::dot(e1, pvec);
    if (std::fabs(det) < eps) {
        return {};
    }
    float invDet = 1.0f / det;
    Vec3 tvec = ray.origin - v0.position;
    float u = Vec3::dot(tvec, pvec) * invDet;
    if (u < 0.0f || u > 1.0f) {
        return {};
    }
    Vec3 qvec = Vec3::cross(tvec, e1);
    float v = Vec3::dot(ray.direction, qvec) * invDet;
    if (v < 0.0f || u + v > 1.0f) {
        return {};
    }
    float t = Vec3::dot(e2, qvec) * invDet;
    if (t < 1e-4f) {
        return {};
    }

    HitInfo hit;
    hit.hit = true;
    hit.t = t;
    hit.position = ray.origin + ray.direction * t;

    if (v0.hasNormal && v1.hasNormal && v2.hasNormal) {
        Vec3 n = (1.0f - u - v) * v0.normal + u * v1.normal + v * v2.normal;
        hit.normal = n.normalized();
    } else {
        hit.normal = Vec3::cross(e1, e2).normalized();
    }

    if (v0.hasUV && v1.hasUV && v2.hasUV) {
        Vec3 uv = (1.0f - u - v) * v0.uv + u * v1.uv + v * v2.uv;
        hit.uv = uv;
    }

    hit.color = color;
    hit.material = material;
    return hit;
}

AABB Triangle::boundsLocal() const {
    AABB b = AABB::invalid();
    b.expand(v0.position);
    b.expand(v1.position);
    b.expand(v2.position);
    return b;
}
