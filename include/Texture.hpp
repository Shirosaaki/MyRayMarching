#pragma once

#include <string>
#include <vector>

#include "Color.hpp"

class Texture2D {
public:
    bool loadFromFile(const std::string& path);
    Color sample(float u, float v) const;

private:
    int width{0};
    int height{0};
    std::vector<Color> pixels;
};
