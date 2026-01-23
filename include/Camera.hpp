#pragma once

#include "Math.hpp"
#include "Ray.hpp"

struct Camera {
    int width{300};
    int height{300};
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 rotation{0.0f, 0.0f, 0.0f};
    float fov{72.0f};

    Ray getRay(float u, float v) const;
};
