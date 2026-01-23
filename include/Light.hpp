#pragma once

#include "Color.hpp"
#include "Math.hpp"

enum class LightType {
    Point,
    Directional
};

struct Light {
    LightType type{LightType::Point};
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 direction{0.0f, -1.0f, 0.0f};
    Color color{1.0f, 1.0f, 1.0f};
    float intensity{1.0f};
};
