#pragma once

#include "Primitive.hpp"

class Plane : public Primitive {
public:
    Vec3 normal{0.0f, 1.0f, 0.0f};
    float distance{0.0f};
    Color color{1.0f, 1.0f, 1.0f};
    Material material{};

    Plane(const Vec3& n, float d, const Color& col, const Material& mat)
        : normal(n.normalized()), distance(d), color(col), material(mat) {}

    HitInfo intersectLocal(const Ray& ray) const override;
    bool isBounded() const override { return false; }
    AABB boundsLocal() const override { return AABB::invalid(); }
};
