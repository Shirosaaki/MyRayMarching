#include "Camera.hpp"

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
