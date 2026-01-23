#pragma once

#include <memory>
#include <vector>

#include "Camera.hpp"
#include "Light.hpp"
#include "Primitive.hpp"

struct Scene {
    Camera camera;
    std::vector<std::unique_ptr<Primitive>> primitives;
    std::vector<Light> lights;
    float ambient{0.2f};
    float diffuse{0.8f};
    int maxDepth{3};

    void addPrimitive(std::unique_ptr<Primitive> primitive) {
        primitives.emplace_back(std::move(primitive));
    }
};
