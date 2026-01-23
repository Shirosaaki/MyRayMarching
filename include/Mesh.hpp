#pragma once

#include <vector>

#include "Primitive.hpp"
#include "Triangle.hpp"

class Mesh : public Primitive {
public:
    std::vector<Triangle> triangles;

    Mesh() = default;

    HitInfo intersectLocal(const Ray& ray) const override;
    AABB boundsLocal() const override;
};
