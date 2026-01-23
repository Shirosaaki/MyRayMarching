#include "Image.hpp"

#include <fstream>

#include <SFML/Graphics/Image.hpp>

namespace {

void unpack(uint32_t packed, uint8_t& r, uint8_t& g, uint8_t& b, uint8_t& a) {
    r = static_cast<uint8_t>(packed & 0xFFu);
    g = static_cast<uint8_t>((packed >> 8) & 0xFFu);
    b = static_cast<uint8_t>((packed >> 16) & 0xFFu);
    a = static_cast<uint8_t>((packed >> 24) & 0xFFu);
}

} // namespace

bool ImageWriter::savePPM(const std::string& path, const std::atomic<uint32_t>* pixels, int width, int height) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }

    out << "P6\n" << width << " " << height << "\n255\n";

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint32_t packed = pixels[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)]
                                  .load(std::memory_order_relaxed);
            uint8_t r, g, b, a;
            unpack(packed, r, g, b, a);
            out.write(reinterpret_cast<char*>(&r), 1);
            out.write(reinterpret_cast<char*>(&g), 1);
            out.write(reinterpret_cast<char*>(&b), 1);
        }
    }

    return true;
}

bool ImageWriter::savePNG(const std::string& path, const std::atomic<uint32_t>* pixels, int width, int height) {
    sf::Image image;
    image.create(static_cast<unsigned int>(width), static_cast<unsigned int>(height));

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint32_t packed = pixels[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)]
                                  .load(std::memory_order_relaxed);
            uint8_t r, g, b, a;
            unpack(packed, r, g, b, a);
            image.setPixel(static_cast<unsigned int>(x), static_cast<unsigned int>(y), sf::Color(r, g, b, a));
        }
    }

    return image.saveToFile(path);
}
