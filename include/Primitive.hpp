#pragma once

#include "Math.hpp"
#include "Color.hpp"
#include "Material.hpp"
#include "Ray.hpp"

struct HitInfo {
    float t{0.0f};
    Vec3 position;
    Vec3 normal;
    Color color;
    Material material;
    Vec3 uv{0.0f, 0.0f, 0.0f};
    bool hit{false};
};

class Primitive {
public:
    virtual ~Primitive() = default;
    Transform transform{};

    HitInfo intersect(const Ray& ray) const {
        Ray local{transform.toLocalPoint(ray.origin), transform.toLocalDir(ray.direction)};
        HitInfo hit = intersectLocal(local);
        if (!hit.hit) return hit;
        hit.position = transform.toWorldPoint(hit.position);
        hit.normal = transform.toWorldNormal(hit.normal).normalized();
        return hit;
    }

    virtual HitInfo intersectLocal(const Ray& ray) const = 0;
    virtual bool isBounded() const { return true; }
    virtual AABB boundsLocal() const = 0;
    virtual AABB boundsWorld() const {
        if (!isBounded()) return AABB::invalid();
        AABB local = boundsLocal();
        AABB world = AABB::invalid();
        Vec3 corners[8] = {
            {local.min.x, local.min.y, local.min.z},
            {local.max.x, local.min.y, local.min.z},
            {local.min.x, local.max.y, local.min.z},
            {local.max.x, local.max.y, local.min.z},
            {local.min.x, local.min.y, local.max.z},
            {local.max.x, local.min.y, local.max.z},
            {local.min.x, local.max.y, local.max.z},
            {local.max.x, local.max.y, local.max.z}
        };
        for (const auto& c : corners) {
            world.expand(transform.toWorldPoint(c));
        }
        return world;
    }
};
