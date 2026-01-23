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
    bool hit{false};
};

class Primitive {
public:
    virtual ~Primitive() = default;
    virtual HitInfo intersect(const Ray& ray) const = 0;
};
