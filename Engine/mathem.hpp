#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;

    Vec3() = default;
    Vec3(float xx, float yy, float zz, float ww = 1.0f) : x(xx), y(yy), z(zz), w(ww) {}

    Vec3 operator+(const Vec3& other) const { return {x + other.x, y + other.y, z + other.z, w}; }
    Vec3 operator-(const Vec3& other) const { return {x - other.x, y - other.y, z - other.z, w}; }
    Vec3 operator-() const { return {-x, -y, -z, w}; }
    Vec3 operator*(float scalar) const { return {x * scalar, y * scalar, z * scalar, w}; }
    Vec3 operator/(float scalar) const {
        if (std::abs(scalar) < 1e-6f) throw std::runtime_error("Division by zero in Vec3");
        return {x / scalar, y / scalar, z / scalar, w};
    }

    Vec3& operator+=(const Vec3& other) { x += other.x; y += other.y; z += other.z; return *this; }
    Vec3& operator-=(const Vec3& other) { x -= other.x; y -= other.y; z -= other.z; return *this; }
    Vec3& operator*=(float scalar) { x *= scalar; y *= scalar; z *= scalar; return *this; }
    Vec3& operator/=(float scalar) { return *this = *this / scalar; }

    float length() const { return std::sqrt(x * x + y * y + z * z); }
    void normalize() {
        const float len = length();
        if (len < 1e-6f) {
            x = 0.0f; y = 0.0f; z = 0.0f; return;
        }
        x /= len; y /= len; z /= len;
    }
    Vec3 normalized() const {
        Vec3 v(*this); v.normalize(); return v;
    }
};

inline Vec3 operator*(float scalar, const Vec3& v) { return v * scalar; }
inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
        1.0f
    };
}

struct Matrix4 {
    std::array<std::array<float, 4>, 4> m{};

    static Matrix4 identity() {
        Matrix4 out{};
        out.m[0][0] = 1.0f; out.m[1][1] = 1.0f; out.m[2][2] = 1.0f; out.m[3][3] = 1.0f;
        return out;
    }

    static Matrix4 rotationX(float angle) {
        Matrix4 out = identity();
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        out.m[1][1] = c; out.m[1][2] = s;
        out.m[2][1] = -s; out.m[2][2] = c;
        return out;
    }

    static Matrix4 rotationY(float angle) {
        Matrix4 out = identity();
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        out.m[0][0] = c; out.m[0][2] = s;
        out.m[2][0] = -s; out.m[2][2] = c;
        return out;
    }

    static Matrix4 rotationZ(float angle) {
        Matrix4 out = identity();
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        out.m[0][0] = c; out.m[0][1] = s;
        out.m[1][0] = -s; out.m[1][1] = c;
        return out;
    }

    static Matrix4 perspective(float fovY, float aspect, float nearPlane, float farPlane) {
        Matrix4 out{};
        const float f = 1.0f / std::tan(fovY * 0.5f * static_cast<float>(M_PI / 180.0));
        out.m[0][0] = f / aspect;
        out.m[1][1] = f;
        out.m[2][2] = (farPlane + nearPlane) / (nearPlane - farPlane);
        out.m[2][3] = -1.0f;
        out.m[3][2] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
        out.m[3][3] = 0.0f;
        return out;
    }

    static Matrix4 translation(float x, float y, float z) {
        Matrix4 out = identity();
        out.m[3][0] = x;
        out.m[3][1] = y;
        out.m[3][2] = z;
        return out;
    }

    static Matrix4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
        const Vec3 f = (target - eye).normalized();
        const Vec3 r = cross(f, up).normalized();
        const Vec3 u = cross(r, f);

        Matrix4 out = identity();
        out.m[0][0] = r.x; out.m[0][1] = u.x; out.m[0][2] = -f.x; out.m[0][3] = 0.0f;
        out.m[1][0] = r.y; out.m[1][1] = u.y; out.m[1][2] = -f.y; out.m[1][3] = 0.0f;
        out.m[2][0] = r.z; out.m[2][1] = u.z; out.m[2][2] = -f.z; out.m[2][3] = 0.0f;
        out.m[3][0] = -dot(r, eye); out.m[3][1] = -dot(u, eye); out.m[3][2] = dot(f, eye); out.m[3][3] = 1.0f;
        return out;
    }

    Matrix4 operator*(const Matrix4& other) const {
        Matrix4 result{};
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                float sum = 0.0f;
                for (int i = 0; i < 4; ++i) {
                    sum += m[row][i] * other.m[i][col];
                }
                result.m[row][col] = sum;
            }
        }
        return result;
    }

    Vec3 transform(const Vec3& v) const {
        Vec3 out;
        out.x = v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + v.w * m[3][0];
        out.y = v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1] + v.w * m[3][1];
        out.z = v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2] + v.w * m[3][2];
        out.w = v.x * m[0][3] + v.y * m[1][3] + v.z * m[2][3] + v.w * m[3][3];

        if (std::abs(out.w) > 1e-6f) {
            out.x /= out.w; out.y /= out.w; out.z /= out.w;
        }
        return out;
    }
};

inline Vec3 intersectPlane(const Vec3& a, const Vec3& b, const Vec3& planePoint, const Vec3& planeNormal) {
    const Vec3 ab = b - a;
    const float da = dot(a - planePoint, planeNormal);
    const float db = dot(b - planePoint, planeNormal);
    const float t = da / (da - db);
    return a + ab * t;
}

inline float signedDistanceToPlane(const Vec3& point, const Vec3& planePoint, const Vec3& planeNormal) {
    return dot(point - planePoint, planeNormal);
}
