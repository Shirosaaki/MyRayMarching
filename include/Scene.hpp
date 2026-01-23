#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Camera.hpp"
#include "Light.hpp"
#include "Primitive.hpp"

struct Scene {
    struct KeyBindings {
        std::string up{"w"};
        std::string down{"s"};
        std::string left{"a"};
        std::string right{"d"};
    } keys;

    Camera camera;
    std::vector<std::unique_ptr<Primitive>> primitives;
    std::vector<Light> lights;
    float ambient{0.2f};
    float diffuse{0.8f};
    float specular{0.5f};
    float aoStrength{0.0f};
    int aoSamples{4};
    int maxDepth{3};
    int supersample{1};
    bool adaptiveSampling{false};
    float adaptiveThreshold{0.05f};

    void addPrimitive(std::unique_ptr<Primitive> primitive) {
        primitives.emplace_back(std::move(primitive));
    }
};
