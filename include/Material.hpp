#pragma once

#include <string>

#include "Color.hpp"

enum class MaterialType {
    Flat,
    Metal,
    Dielectric
};

enum class TextureType {
    None,
    File,
    Checker,
    Perlin
};

struct TextureInfo {
    TextureType type{TextureType::None};
    std::string path;
    float scale{1.0f};
    Color colorA{1.0f, 1.0f, 1.0f};
    Color colorB{0.0f, 0.0f, 0.0f};
};

struct NormalMapInfo {
    std::string path;
    float strength{1.0f};
    bool enabled{false};
};

struct Material {
    MaterialType type{MaterialType::Flat};
    float reflection{0.0f};
    float transparency{0.0f};
    float refractionIndex{1.0f};
    float specular{0.5f};
    float shininess{32.0f};
    TextureInfo texture{};
    NormalMapInfo normalMap{};
};
