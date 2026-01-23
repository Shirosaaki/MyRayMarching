#pragma once

enum class MaterialType {
    Flat,
    Metal
};

struct Material {
    MaterialType type{MaterialType::Flat};
    float reflection{0.0f};
};
