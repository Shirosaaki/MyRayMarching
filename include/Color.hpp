#pragma once

#include <cstdint>
#include "Math.hpp"

struct Color {
    float r{0.0f};
    float g{0.0f};
    float b{0.0f};

    Color() = default;
    Color(float r_, float g_, float b_) : r(r_), g(g_), b(b_) {}

    Vec3 toVec3() const { return {r, g, b}; }
    static Color fromVec3(const Vec3& v) { return {v.x, v.y, v.z}; }

    uint8_t toByte(float c) const {
        return static_cast<uint8_t>(clamp(c, 0.0f, 1.0f) * 255.0f + 0.5f);
    }

    uint32_t toRGBA() const {
        uint8_t rr = toByte(r);
        uint8_t gg = toByte(g);
        uint8_t bb = toByte(b);
        return (0xFFu << 24) | (static_cast<uint32_t>(bb) << 16) | (static_cast<uint32_t>(gg) << 8) | static_cast<uint32_t>(rr);
    }
};
