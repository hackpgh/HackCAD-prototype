/**
 * @file
 * Points and directions for the renderer, in millimetres or pixels.
 */
#pragma once

#include <cmath>

namespace render {

/** A point or a direction in space. */
struct Vec3 {
    double x = 0, y = 0, z = 0;
    bool operator==(const Vec3 &) const = default;
};

/** A point on the screen: x to the right and y down, in pixels from the upper left corner of the view. */
struct Vec2 {
    double x = 0, y = 0;
    bool operator==(const Vec2 &) const = default;
};

inline Vec3 operator+(const Vec3 &a, const Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(const Vec3 &a) { return {-a.x, -a.y, -a.z}; }
inline Vec3 operator*(const Vec3 &a, double f) { return {a.x * f, a.y * f, a.z * f}; }
inline double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3 &a, const Vec3 &b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double length(const Vec3 &a) { return std::sqrt(dot(a, a)); }
/** The same direction with length 1; zero stays zero. */
inline Vec3 normalized(const Vec3 &a) {
    const double l = length(a);
    return l > 0 ? a * (1 / l) : a;
}

inline Vec2 operator+(const Vec2 &a, const Vec2 &b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(const Vec2 &a, const Vec2 &b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(const Vec2 &a, double f) { return {a.x * f, a.y * f}; }
inline double dot(const Vec2 &a, const Vec2 &b) { return a.x * b.x + a.y * b.y; }
inline double length(const Vec2 &a) { return std::sqrt(dot(a, a)); }

} // namespace render
