// The places where the triangles of a face meet, for tests that point exactly at them (R-VIEW-003.C9).
#pragma once

#include "scene.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace seams {

struct Seams {
    std::vector<render::Vec3> corners; ///< Those with triangles all around them.
    std::vector<std::pair<render::Vec3, render::Vec3>> sides; ///< Those of two triangles.
};

// Of the triangles of one face, or of a body that is one face.
inline Seams of(const render::Body &body, render::Range triangles) {
    std::map<std::pair<std::uint32_t, std::uint32_t>, int> sides;
    for (std::size_t i = triangles.first; i < triangles.first + triangles.count; i += 3) {
        for (std::size_t k = 0; k < 3; ++k) {
            const auto a = body.triangles[i + k], b = body.triangles[i + (k + 1) % 3];
            ++sides[std::minmax(a, b)];
        }
    }
    std::set<std::uint32_t> corners, outline;
    for (const auto &[side, count] : sides)
        (count == 2 ? corners : outline).insert({side.first, side.second});
    const auto at = [&](std::uint32_t i) {
        const auto &p = body.vertices[i].position;
        return render::Vec3{p[0], p[1], p[2]};
    };
    Seams found;
    for (const auto corner : corners)
        if (!outline.contains(corner))
            found.corners.push_back(at(corner));
    for (const auto &[side, count] : sides)
        if (count == 2)
            found.sides.emplace_back(at(side.first), at(side.second));
    return found;
}

inline Seams of(const render::Body &body) { return of(body, {0, static_cast<std::uint32_t>(body.triangles.size())}); }

} // namespace seams
