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

Vec3 rotateEuler(const Vec3& v, const Vec3& rotDeg) {
    float rx = degToRad(rotDeg.x);
    float ry = degToRad(rotDeg.y);
    float rz = degToRad(rotDeg.z);

    float cx = std::cos(rx), sx = std::sin(rx);
    float cy = std::cos(ry), sy = std::sin(ry);
    float cz = std::cos(rz), sz = std::sin(rz);

    Vec3 r = v;
    Vec3 rxv{r.x, r.y * cx - r.z * sx, r.y * sx + r.z * cx};
    Vec3 ryv{rxv.x * cy + rxv.z * sy, rxv.y, -rxv.x * sy + rxv.z * cy};
    Vec3 rzv{ryv.x * cz - ryv.y * sz, ryv.x * sz + ryv.y * cz, ryv.z};
    return rzv;
}

Vec3 rotateEulerInverse(const Vec3& v, const Vec3& rotDeg) {
    // Inverse rotation: apply negative angles in reverse order
    float rx = degToRad(-rotDeg.x);
    float ry = degToRad(-rotDeg.y);
    float rz = degToRad(-rotDeg.z);

    float cx = std::cos(rx), sx = std::sin(rx);
    float cy = std::cos(ry), sy = std::sin(ry);
    float cz = std::cos(rz), sz = std::sin(rz);

    Vec3 r = v;
    Vec3 rzr{r.x * cz - r.y * sz, r.x * sz + r.y * cz, r.z};
    Vec3 ryr{rzr.x * cy + rzr.z * sy, rzr.y, -rzr.x * sy + rzr.z * cy};
    Vec3 rxr{ryr.x, ryr.y * cx - ryr.z * sx, ryr.y * sx + ryr.z * cx};
    return rxr;
}
