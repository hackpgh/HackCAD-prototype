/**
 * @file
 * Small vector arithmetic of the print preparation (A-PRT-1): orienting, the support check and packing.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace core::print {

using kernel::Vec3;

inline Vec3 operator+(const Vec3 &a, const Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(const Vec3 &a, double by) { return {a.x * by, a.y * by, a.z * by}; }
inline double dot_of(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross_of(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length_of(const Vec3 &a) { return std::sqrt(dot_of(a, a)); }
/** The vector at length 1; the zero vector stays zero. */
inline Vec3 unit(const Vec3 &a) {
    const double length = length_of(a);
    return length > 0 ? a * (1 / length) : a;
}

/** A turn: three rows. */
using Turn = std::array<Vec3, 3>;

inline Vec3 turned(const Turn &turn, const Vec3 &a) { return {dot_of(turn[0], a), dot_of(turn[1], a), dot_of(turn[2], a)}; }

/**
 * The turn that brings `down` to -Z, the shortest one, so that a body lying as it was modelled keeps its axes. The turn
 * of a body standing on its head is the half turn about X.
 */
inline Turn turn_down(const Vec3 &down) {
    const Vec3 to{0, 0, -1};
    const Vec3 from = unit(down);
    const double cosine = dot_of(from, to);
    if (cosine > 1 - 1e-12)
        return {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    if (cosine < -1 + 1e-12)
        return {Vec3{1, 0, 0}, Vec3{0, -1, 0}, Vec3{0, 0, -1}};
    const Vec3 axis = unit(cross_of(from, to));
    const double sine = std::sqrt(1 - cosine * cosine), rest = 1 - cosine;
    const auto &[x, y, z] = axis;
    return {Vec3{cosine + x * x * rest, x * y * rest - z * sine, x * z * rest + y * sine},
            Vec3{y * x * rest + z * sine, cosine + y * y * rest, y * z * rest - x * sine},
            Vec3{z * x * rest - y * sine, z * y * rest + x * sine, cosine + z * z * rest}};
}

/** The first of a group joined by `parents` (union-find, with the path halved on the way). */
inline std::size_t group_root(std::vector<std::size_t> &parents, std::size_t i) {
    while (parents[i] != i)
        i = parents[i] = parents[parents[i]];
    return i;
}

} // namespace core::print
