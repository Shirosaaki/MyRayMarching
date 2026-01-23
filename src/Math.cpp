#include "Math.hpp"

#include <algorithm>
#include <limits>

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

Mat3 Mat3::identity() {
    return {};
}

Mat3 Mat3::rotation(const Vec3& rotDeg) {
    float rx = degToRad(rotDeg.x);
    float ry = degToRad(rotDeg.y);
    float rz = degToRad(rotDeg.z);

    float cx = std::cos(rx), sx = std::sin(rx);
    float cy = std::cos(ry), sy = std::sin(ry);
    float cz = std::cos(rz), sz = std::sin(rz);

    Mat3 rxm{{{1.0f, 0.0f, 0.0f}, {0.0f, cx, -sx}, {0.0f, sx, cx}}};
    Mat3 rym{{{cy, 0.0f, sy}, {0.0f, 1.0f, 0.0f}, {-sy, 0.0f, cy}}};
    Mat3 rzm{{{cz, -sz, 0.0f}, {sz, cz, 0.0f}, {0.0f, 0.0f, 1.0f}}};

    return rzm * rym * rxm;
}

Mat3 Mat3::scale(const Vec3& s) {
    return {{{s.x, 0.0f, 0.0f}, {0.0f, s.y, 0.0f}, {0.0f, 0.0f, s.z}}};
}

Mat3 Mat3::shear(float xy, float xz, float yx, float yz, float zx, float zy) {
    return {{{1.0f, xy, xz}, {yx, 1.0f, yz}, {zx, zy, 1.0f}}};
}

Mat3 Mat3::operator*(const Mat3& other) const {
    Mat3 r = Mat3::identity();
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            r.m[i][j] = 0.0f;
            for (int k = 0; k < 3; ++k) {
                r.m[i][j] += m[i][k] * other.m[k][j];
            }
        }
    }
    return r;
}

Vec3 Mat3::operator*(const Vec3& v) const {
    return {
        m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
        m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
        m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
    };
}

Mat3 Mat3::transposed() const {
    Mat3 r = Mat3::identity();
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            r.m[i][j] = m[j][i];
        }
    }
    return r;
}

Mat3 Mat3::inversed() const {
    float det =
        m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
        m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
        m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);

    if (std::fabs(det) < 1e-8f) {
        return Mat3::identity();
    }

    float invDet = 1.0f / det;
    Mat3 r;
    r.m[0][0] = invDet * (m[1][1] * m[2][2] - m[1][2] * m[2][1]);
    r.m[0][1] = invDet * (m[0][2] * m[2][1] - m[0][1] * m[2][2]);
    r.m[0][2] = invDet * (m[0][1] * m[1][2] - m[0][2] * m[1][1]);
    r.m[1][0] = invDet * (m[1][2] * m[2][0] - m[1][0] * m[2][2]);
    r.m[1][1] = invDet * (m[0][0] * m[2][2] - m[0][2] * m[2][0]);
    r.m[1][2] = invDet * (m[0][2] * m[1][0] - m[0][0] * m[1][2]);
    r.m[2][0] = invDet * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    r.m[2][1] = invDet * (m[0][1] * m[2][0] - m[0][0] * m[2][1]);
    r.m[2][2] = invDet * (m[0][0] * m[1][1] - m[0][1] * m[1][0]);
    return r;
}

AABB AABB::fromCenterRadius(const Vec3& c, float r) {
    return {c - Vec3{r, r, r}, c + Vec3{r, r, r}};
}

AABB AABB::invalid() {
    return {Vec3{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()},
            Vec3{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()}};
}

void AABB::expand(const Vec3& p) {
    min.x = std::min(min.x, p.x);
    min.y = std::min(min.y, p.y);
    min.z = std::min(min.z, p.z);
    max.x = std::max(max.x, p.x);
    max.y = std::max(max.y, p.y);
    max.z = std::max(max.z, p.z);
}

void AABB::expand(const AABB& b) {
    expand(b.min);
    expand(b.max);
}

bool AABB::hit(const Vec3& origin, const Vec3& invDir, const int sign[3], float tMin, float tMax) const {
    float tmin = ((sign[0] ? max.x : min.x) - origin.x) * invDir.x;
    float tmax = ((sign[0] ? min.x : max.x) - origin.x) * invDir.x;
    float tymin = ((sign[1] ? max.y : min.y) - origin.y) * invDir.y;
    float tymax = ((sign[1] ? min.y : max.y) - origin.y) * invDir.y;

    if ((tmin > tymax) || (tymin > tmax)) return false;
    if (tymin > tmin) tmin = tymin;
    if (tymax < tmax) tmax = tymax;

    float tzmin = ((sign[2] ? max.z : min.z) - origin.z) * invDir.z;
    float tzmax = ((sign[2] ? min.z : max.z) - origin.z) * invDir.z;
    if ((tmin > tzmax) || (tzmin > tmax)) return false;
    if (tzmin > tmin) tmin = tzmin;
    if (tzmax < tmax) tmax = tzmax;

    return (tmin < tMax) && (tmax > tMin);
}

Transform Transform::fromTRS(const Vec3& translation, const Vec3& rotationDeg, const Vec3& scale, const Shear& shear) {
    Mat3 s = Mat3::scale(scale);
    Mat3 sh = Mat3::shear(shear.xy, shear.xz, shear.yx, shear.yz, shear.zx, shear.zy);
    Mat3 r = Mat3::rotation(rotationDeg);
    Mat3 basis = r * sh * s;
    Mat3 inv = basis.inversed();
    Transform t;
    t.basis = basis;
    t.invBasis = inv;
    t.normalMatrix = inv.transposed();
    t.translation = translation;
    return t;
}

Transform Transform::fromMatrix(const Mat3& basis, const Vec3& translation) {
    Transform t;
    t.basis = basis;
    t.invBasis = basis.inversed();
    t.normalMatrix = t.invBasis.transposed();
    t.translation = translation;
    return t;
}

Vec3 Transform::toLocalPoint(const Vec3& p) const {
    return invBasis * (p - translation);
}

Vec3 Transform::toLocalDir(const Vec3& d) const {
    return invBasis * d;
}

Vec3 Transform::toWorldPoint(const Vec3& p) const {
    return basis * p + translation;
}

Vec3 Transform::toWorldNormal(const Vec3& n) const {
    return (normalMatrix * n).normalized();
}
