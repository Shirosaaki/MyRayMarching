#pragma once

#include "Primitive.hpp"

class Cylinder : public Primitive {
public:
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 rotation{0.0f, 0.0f, 0.0f};
    float radius{1.0f};
    float height{1.0f};
    Color color{1.0f, 1.0f, 1.0f};
    Material material{};

    Cylinder(const Vec3& pos, const Vec3& rot, float r, float h, const Color& col, const Material& mat)
        : position(pos), rotation(rot), radius(r), height(h), color(col), material(mat) {}

    HitInfo intersect(const Ray& ray) const override;
};
