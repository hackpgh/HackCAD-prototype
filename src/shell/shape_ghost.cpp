/**
 * @file
 * The ghost of a revolve or loft before it is added (SCR-MODEL-13 S2).
 */
#include "shape_ghost.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>
#include <vector>

namespace {

using render::Vec2;
using render::Vec3;

constexpr double BESIDE = 1e-6; ///< In mm: a point this close to the axis lies on it, as for the core.

/** A point turned about an axis through `origin` along `along` (length 1) by an angle in radians, right-handed. */
Vec3 turned(const Vec3 &point, const Vec3 &origin, const Vec3 &along, double angle) {
    const Vec3 v = point - origin;
    const double c = std::cos(angle), s = std::sin(angle);
    return origin + v * c + render::cross(along, v) * s + along * (render::dot(along, v) * (1 - c));
}

} // namespace

bool crossesAxis(const Outlines &outlines, const Vec2 &from, const Vec2 &to) {
    const Vec2 along = to - from;
    const double size = render::length(along);
    if (outlines.empty() || !(size > 0))
        return false;
    bool left = false, right = false;
    for (const auto &outline : outlines) // a text has more than one that is not a hole
        for (const auto &point : outline) {
            const double side = (along.x * (point.y - from.y) - along.y * (point.x - from.x)) / size;
            left = left || side > BESIDE;
            right = right || side < -BESIDE;
        }
    return left && right;
}

std::vector<std::vector<Vec3>> revolveGhost(const render::Plane &plane, const Outlines &outlines, const Vec2 &from, const Vec2 &to,
                                            double degrees) {
    std::vector<std::vector<Vec3>> lines;
    const Vec3 origin = plane.at(from), axis = plane.at(to) - origin;
    if (outlines.empty() || !(render::length(axis) > 0) || !(degrees > 0))
        return lines;
    const Vec3 along = render::normalized(axis);
    const double all = std::min(degrees, 360.0) * std::numbers::pi / 180;
    // The profile at its start, at its end, and about every 90° between them.
    const int copies = std::max(1, static_cast<int>(std::ceil(degrees / 90 - 1e-9)));
    for (int i = 0; i <= copies; ++i) {
        if (i == copies && degrees >= 360 - 1e-9)
            break; // a full turn ends where it started
        for (const auto &outline : outlines) {
            std::vector<Vec3> copy;
            for (const auto &point : outline)
                copy.push_back(turned(plane.at(point), origin, along, all * i / copies));
            if (!outline.empty())
                copy.push_back(copy.front());
            lines.push_back(std::move(copy));
        }
    }
    // The paths of up to 8 points of the outer outline, spread over it.
    const auto &outer = outlines.front();
    const std::size_t count = std::min<std::size_t>(8, outer.size());
    const int pieces = std::max(2, static_cast<int>(std::ceil(degrees / 360 * 96)));
    for (std::size_t k = 0; k < count; ++k) {
        const Vec3 point = plane.at(outer[k * outer.size() / count]);
        std::vector<Vec3> path;
        for (int i = 0; i <= pieces; ++i)
            path.push_back(turned(point, origin, along, all * i / pieces));
        lines.push_back(std::move(path));
    }
    return lines;
}

Vec3 middleOf(const render::Plane &plane, const std::vector<Vec2> &outline) {
    Vec2 sum{};
    for (const auto &point : outline)
        sum = sum + point;
    return plane.at(outline.empty() ? sum : sum * (1.0 / static_cast<double>(outline.size())));
}

bool foldsBack(const std::vector<Vec3> &middles) {
    for (std::size_t i = 2; i < middles.size(); ++i)
        if (render::dot(middles[i - 1] - middles[i - 2], middles[i] - middles[i - 1]) < 0)
            return true;
    return false;
}
