#pragma once

#include <cmath>
#include <cstdint>

struct Vec3 {
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};

    Vec3() = default;
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    Vec3 operator+(const Vec3& other) const { return {x + other.x, y + other.y, z + other.z}; }
    Vec3 operator-(const Vec3& other) const { return {x - other.x, y - other.y, z - other.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator*(const Vec3& other) const { return {x * other.x, y * other.y, z * other.z}; }
    Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }

    Vec3& operator+=(const Vec3& other) {
        x += other.x; y += other.y; z += other.z; return *this;
    }
    Vec3& operator-=(const Vec3& other) {
        x -= other.x; y -= other.y; z -= other.z; return *this;
    }
    Vec3& operator*=(float s) {
        x *= s; y *= s; z *= s; return *this;
    }

    float length() const { return std::sqrt(x*x + y*y + z*z); }
    Vec3 normalized() const {
        float len = length();
        if (len == 0.0f) return {0.0f, 0.0f, 0.0f};
        return {x / len, y / len, z / len};
    }

    static float dot(const Vec3& a, const Vec3& b) {
        return a.x*b.x + a.y*b.y + a.z*b.z;
    }

    static Vec3 cross(const Vec3& a, const Vec3& b) {
        return {
            a.y*b.z - a.z*b.y,
            a.z*b.x - a.x*b.z,
            a.x*b.y - a.y*b.x
        };
    }
};

inline Vec3 operator*(float s, const Vec3& v) { return v * s; }

struct Vec4 {
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
    float w{0.0f};

    Vec4() = default;
    Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
};

struct Mat3 {
    float m[3][3]{{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};

    static Mat3 identity();
    static Mat3 rotation(const Vec3& rotDeg);
    static Mat3 scale(const Vec3& s);
    static Mat3 shear(float xy, float xz, float yx, float yz, float zx, float zy);

    Mat3 operator*(const Mat3& other) const;
    Vec3 operator*(const Vec3& v) const;
    Mat3 transposed() const;
    Mat3 inversed() const;
};

struct AABB {
    Vec3 min{0.0f, 0.0f, 0.0f};
    Vec3 max{0.0f, 0.0f, 0.0f};

    static AABB fromCenterRadius(const Vec3& c, float r);
    static AABB invalid();
    void expand(const Vec3& p);
    void expand(const AABB& b);
    bool hit(const Vec3& origin, const Vec3& invDir, const int sign[3], float tMin, float tMax) const;
};

struct Transform {
    Mat3 basis{Mat3::identity()};
    Mat3 invBasis{Mat3::identity()};
    Mat3 normalMatrix{Mat3::identity()};
    Vec3 translation{0.0f, 0.0f, 0.0f};

    struct Shear {
        float xy{0.0f};
        float xz{0.0f};
        float yx{0.0f};
        float yz{0.0f};
        float zx{0.0f};
        float zy{0.0f};
    };

    static Transform fromTRS(const Vec3& translation, const Vec3& rotationDeg, const Vec3& scale, const Shear& shear);
    static Transform fromMatrix(const Mat3& basis, const Vec3& translation);

    Vec3 toLocalPoint(const Vec3& p) const;
    Vec3 toLocalDir(const Vec3& d) const;
    Vec3 toWorldPoint(const Vec3& p) const;
    Vec3 toWorldNormal(const Vec3& n) const;
};

float clamp(float v, float minVal, float maxVal);
float degToRad(float degrees);
Vec3 reflect(const Vec3& v, const Vec3& n);
Vec3 rotateEuler(const Vec3& v, const Vec3& rotDeg);
Vec3 rotateEulerInverse(const Vec3& v, const Vec3& rotDeg);
