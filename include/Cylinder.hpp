#pragma once

#include "Primitive.hpp"

class Cylinder : public Primitive {
public:
    float radius{1.0f};
    float height{1.0f};
    Color color{1.0f, 1.0f, 1.0f};
    Material material{};

    Cylinder(float r, float h, const Color& col, const Material& mat)
        : radius(r), height(h), color(col), material(mat) {}

    HitInfo intersectLocal(const Ray& ray) const override;
    AABB boundsLocal() const override;
};
