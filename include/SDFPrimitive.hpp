#pragma once

#include "Primitive.hpp"

enum class SDFType {
    Torus,
    Tanglecube,
    Mandelbulb,
    Mobius
};

class SDFPrimitive : public Primitive {
public:
    SDFType type{SDFType::Torus};
    Vec3 params{1.0f, 0.25f, 0.0f};
    int iterations{8};
    Color color{1.0f, 1.0f, 1.0f};
    Material material{};

    SDFPrimitive(SDFType t, const Vec3& p, int it, const Color& col, const Material& mat)
        : type(t), params(p), iterations(it), color(col), material(mat) {}

    HitInfo intersectLocal(const Ray& ray) const override;
    AABB boundsLocal() const override;

private:
    float sdf(const Vec3& p) const;
    Vec3 sdfNormal(const Vec3& p) const;
};
