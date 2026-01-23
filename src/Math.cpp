#include "Math.hpp"

float clamp(float v, float minVal, float maxVal) {
    if (v < minVal) return minVal;
    if (v > maxVal) return maxVal;
    return v;
}

float degToRad(float degrees) {
    return degrees * static_cast<float>(M_PI) / 180.0f;
}

Vec3 reflect(const Vec3& v, const Vec3& n) {
    return v - 2.0f * Vec3::dot(v, n) * n;
}
