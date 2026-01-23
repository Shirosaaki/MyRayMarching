#pragma once

#include "Primitive.hpp"

class Sphere : public Primitive {
public:
    Vec3 center{0.0f, 0.0f, 0.0f};
    float radius{1.0f};
    Color color{1.0f, 1.0f, 1.0f};
    Material material{};

    Sphere(const Vec3& c, float r, const Color& col, const Material& mat)
        : center(c), radius(r), color(col), material(mat) {}

    HitInfo intersectLocal(const Ray& ray) const override;
    AABB boundsLocal() const override;
};
