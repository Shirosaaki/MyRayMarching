#pragma once

#include <string>
#include "Scene.hpp"

class SceneLoader {
public:
    Scene loadFromFile(const std::string& path);
};
