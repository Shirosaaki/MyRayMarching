#include "Camera.hpp"

#include <cmath>

static Vec3 rotateEuler(const Vec3& v, const Vec3& rotDeg) {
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

Ray Camera::getRay(float u, float v) const {
    float aspect = static_cast<float>(width) / static_cast<float>(height);
    float fovScale = std::tan(degToRad(fov * 0.5f));

    float px = (2.0f * u - 1.0f) * aspect * fovScale;
    float py = (1.0f - 2.0f * v) * fovScale;

    // Camera space: X right, Y forward, Z up (right-handed)
    Vec3 dir = Vec3{px, 1.0f, py}.normalized();
    dir = rotateEuler(dir, rotation).normalized();

    return {position, dir};
}
