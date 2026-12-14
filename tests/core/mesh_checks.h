// What a mesh says about itself, for the tests of the kernel adapter and of the C interface.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <utility>
#include <vector>

#include "core/kernel/kernel.h"

namespace checks {

using kernel::Vec3;

inline Vec3 operator-(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3 &a, const Vec3 &b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double length(const Vec3 &a) { return std::sqrt(dot(a, a)); }
inline double degrees_between(const Vec3 &a, const Vec3 &b) {
    return std::atan2(length(cross(a, b)), dot(a, b)) * 180 / std::numbers::pi;
}

struct Facts {
    double volume = 0;
    double surface = 0;
    bool closed = true;             // every side of a triangle is also a side of one other, the other way round
    double worst_facet_angle = 0;   // between triangles of one face that share a side, in degrees
    double worst_normal_length = 0; // how far the length of a normal is from 1
    double least_agreement = 1;     // cosine between a point's normal and its triangle's
};

inline Facts look_at(const kernel::Mesh &mesh) {
    Facts facts;
    // Faces do not share points, so points are the same when they are in the same place.
    std::map<std::array<long long, 3>, int> places;
    const auto place = [&](const Vec3 &p) {
        const std::array key{std::llround(p.x * 1e4), std::llround(p.y * 1e4), std::llround(p.z * 1e4)};
        return places.emplace(key, static_cast<int>(places.size())).first->second;
    };
    std::map<std::pair<int, int>, std::vector<std::size_t>> sides;
    std::vector<Vec3> normals;
    for (const auto &triangle : mesh.triangles) {
        const auto &a = mesh.points.at(triangle.points[0]), &b = mesh.points.at(triangle.points[1]),
                   &c = mesh.points.at(triangle.points[2]);
        const Vec3 normal = cross(b.position - a.position, c.position - a.position);
        facts.volume += dot(a.position, cross(b.position, c.position)) / 6;
        facts.surface += length(normal) / 2;
        for (const auto *point : {&a, &b, &c}) {
            facts.least_agreement = std::min(facts.least_agreement, dot(normal, point->normal) / length(normal));
            facts.worst_normal_length = std::max(facts.worst_normal_length, std::abs(length(point->normal) - 1));
        }
        const std::array corners{place(a.position), place(b.position), place(c.position)};
        for (std::size_t i = 0; i < 3; ++i)
            sides[{corners[i], corners[(i + 1) % 3]}].push_back(normals.size());
        normals.push_back(normal);
    }
    for (const auto &[side, triangles] : sides) {
        const auto back = sides.find({side.second, side.first});
        if (triangles.size() != 1 || back == sides.end() || back->second.size() != 1) {
            facts.closed = false;
            continue;
        }
        const std::size_t one = triangles[0], other = back->second[0];
        if (mesh.triangles[one].face == mesh.triangles[other].face)
            facts.worst_facet_angle = std::max(facts.worst_facet_angle, degrees_between(normals[one], normals[other]));
    }
    return facts;
}

} // namespace checks
