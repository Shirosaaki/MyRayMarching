#pragma once

#include <atomic>
#include <string>

class ImageWriter {
public:
    static bool savePPM(const std::string& path, const std::atomic<uint32_t>* pixels, int width, int height);
    static bool savePNG(const std::string& path, const std::atomic<uint32_t>* pixels, int width, int height);
};
