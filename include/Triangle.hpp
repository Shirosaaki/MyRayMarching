#pragma once

#include "Primitive.hpp"

struct Vertex {
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 normal{0.0f, 1.0f, 0.0f};
    Vec3 uv{0.0f, 0.0f, 0.0f};
    bool hasNormal{false};
    bool hasUV{false};
};

class Triangle : public Primitive {
public:
    Vertex v0;
    Vertex v1;
    Vertex v2;
    Color color{1.0f, 1.0f, 1.0f};
    Material material{};

    Triangle(const Vertex& a, const Vertex& b, const Vertex& c, const Color& col, const Material& mat)
        : v0(a), v1(b), v2(c), color(col), material(mat) {}

    HitInfo intersectLocal(const Ray& ray) const override;
    AABB boundsLocal() const override;
};
