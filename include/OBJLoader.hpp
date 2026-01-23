#pragma once

#include <string>

#include "Mesh.hpp"

class OBJLoader {
public:
    Mesh load(const std::string& path, const Color& color, const Material& material);
};
