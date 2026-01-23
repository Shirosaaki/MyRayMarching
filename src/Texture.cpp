#include "Texture.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

#include <fstream>
#include <sstream>

#include <SFML/Graphics/Image.hpp>

namespace {

std::string toLower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool readPPM(const std::string& path, int& width, int& height, std::vector<Color>& pixels) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;

    auto nextToken = [&]() -> std::string {
        std::string token;
        while (in >> token) {
            if (!token.empty() && token[0] == '#') {
                std::string line;
                std::getline(in, line);
                continue;
            }
            return token;
        }
        return {};
    };

    std::string magic = nextToken();
    if (magic != "P3" && magic != "P6") return false;

    width = std::stoi(nextToken());
    height = std::stoi(nextToken());
    int maxv = std::stoi(nextToken());
    if (width <= 0 || height <= 0 || maxv <= 0) return false;

    pixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height));
    if (magic == "P3") {
        for (int i = 0; i < width * height; ++i) {
            int r = std::stoi(nextToken());
            int g = std::stoi(nextToken());
            int b = std::stoi(nextToken());
            pixels[static_cast<size_t>(i)] = {r / static_cast<float>(maxv), g / static_cast<float>(maxv), b / static_cast<float>(maxv)};
        }
    } else {
        in.get();
        for (int i = 0; i < width * height; ++i) {
            unsigned char rgb[3];
            in.read(reinterpret_cast<char*>(rgb), 3);
            pixels[static_cast<size_t>(i)] = {rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f};
        }
    }

    return true;
}

} // namespace

bool Texture2D::loadFromFile(const std::string& path) {
    std::string lower = toLower(path);
    if (lower.size() >= 4 && lower.substr(lower.size() - 4) == ".ppm") {
        return readPPM(path, width, height, pixels);
    }

    std::ifstream probe(path, std::ios::binary);
    if (probe) {
        char p = 0;
        char t = 0;
        probe.read(&p, 1);
        probe.read(&t, 1);
        if (p == 'P' && (t == '3' || t == '6')) {
            return readPPM(path, width, height, pixels);
        }
    }

    sf::Image img;
    if (!img.loadFromFile(path)) {
        return false;
    }
    auto size = img.getSize();
    width = static_cast<int>(size.x);
    height = static_cast<int>(size.y);
    pixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height));

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            sf::Color c = img.getPixel(static_cast<unsigned int>(x), static_cast<unsigned int>(y));
            pixels[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)] =
                Color{c.r / 255.0f, c.g / 255.0f, c.b / 255.0f};
        }
    }
    return true;
}

Color Texture2D::sample(float u, float v) const {
    if (width == 0 || height == 0) {
        return {1.0f, 1.0f, 1.0f};
    }
    u = u - std::floor(u);
    v = v - std::floor(v);
    int x = static_cast<int>(u * (width - 1));
    int y = static_cast<int>((1.0f - v) * (height - 1));
    x = std::max(0, std::min(width - 1, x));
    y = std::max(0, std::min(height - 1, y));
    return pixels[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)];
}
