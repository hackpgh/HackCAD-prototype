#include "core/cam/hole_place.h"

#include "core/cam/placement.h"
#include "core/kernel/bores.h"
#include "core/kernel/kernel.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** Lengths this close are the same, in mm. */
constexpr double SAME = 1e-3;
/** How far a place is looked at beside a wall, so that the wall itself does not count, in mm. */
constexpr double BESIDE = 0.01;
/** How many places are looked at around a bit. */
constexpr int AROUND = 24;

/** Places around a middle, and the middle itself. */
std::vector<Point> spots(Point at, double radius) {
    std::vector<Point> result{at};
    for (int i = 0; radius > 0 && i < AROUND; ++i) {
        const double angle = 2 * std::numbers::pi * i / AROUND;
        result.push_back(at + Point{std::cos(angle), std::sin(angle)} * radius);
    }
    return result;
}

} // namespace

HoleReader::HoleReader(const Workpiece &piece) : piece_(piece) {
    const auto walls = kernel::hollow_walls(piece.body->shape());
    if (!walls)
        return;
    for (const auto &one : *walls) {
        const auto end = [&](double along) { return piece.frame.in_machine({one.at.x + one.axis.x * along, one.at.y + one.axis.y * along, one.at.z + one.axis.z * along}); };
        const auto a = end(one.from), b = end(one.to);
        if (std::hypot(a.x - b.x, a.y - b.y) > SAME) {
            leaning_.push_back(one.face);
            continue;
        }
        const bool up = b.z > a.z;
        walls_.push_back({.face = one.face, .cone = one.cone, .at = {a.x, a.y}, .top = std::max(a.z, b.z), .bottom = std::min(a.z, b.z),
                          .above = up ? one.other : one.radius, .below = up ? one.radius : one.other, .sweep = one.sweep});
    }
}

const HoleReader::Wall *HoleReader::wall(std::uint32_t face) const {
    const auto found = std::ranges::find(walls_, face, &Wall::face);
    return found == walls_.end() ? nullptr : &*found;
}

bool HoleReader::is_whole(const Wall &wall) const {
    double sweep = 0;
    for (const auto &one : walls_)
        if (one.cone == wall.cone && apart(one.at, wall.at) < SAME && std::abs(one.above - wall.above) < SAME && one.top > wall.bottom + SAME && one.bottom < wall.top - SAME)
            sweep += one.sweep;
    return sweep > 2 * std::numbers::pi - 0.01;
}

bool HoleReader::open_below(Point at, double z, double radius) const {
    if (z <= piece_.bottom + SAME)
        return true; // below the whole part; a board has hundreds of such holes, and a look at each takes time
    std::vector<kernel::Vec3> points;
    for (const auto spot : spots(at, radius - BESIDE))
        points.push_back(piece_.frame.in_model({spot.x, spot.y, z - BESIDE}));
    const auto up = piece_.frame.z;
    const auto met = kernel::meets(piece_.body->shape(), points, {-up.x, -up.y, -up.z});
    return met && std::ranges::none_of(*met, [](bool one) { return one; });
}

std::vector<std::uint32_t> HoleReader::on_axis(Point at) const {
    std::vector<std::uint32_t> result;
    for (const auto &one : walls_)
        if (apart(one.at, at) < SAME)
            result.push_back(one.face);
    return result;
}

bool HoleReader::is_free(Point at, double tip, double from, double radius, double narrow, double rise) const {
    if (from >= piece_.top - SAME)
        return true; // nothing of the part is above its top
    constexpr int STEPS = 24;
    std::vector<kernel::Vec3> inside, above;
    const auto wide = [&](double z) { return std::min(radius, narrow + (z - tip) * rise); };
    // From where the hole ends to the top of the part the bit may only be where nothing is.
    for (int i = 0; i <= STEPS; ++i) {
        const double z = from + BESIDE + (piece_.top - from - BESIDE) * i / STEPS;
        for (const auto spot : spots(at, wide(z) - 2 * BESIDE))
            inside.push_back(piece_.frame.in_model({spot.x, spot.y, z}));
    }
    for (const auto spot : spots(at, std::max(0.0, wide(from) - 2 * BESIDE)))
        above.push_back(piece_.frame.in_model({spot.x, spot.y, from + BESIDE}));
    const auto filled = kernel::filled(piece_.body->shape(), inside);
    const auto met = kernel::meets(piece_.body->shape(), above, piece_.frame.z);
    const auto none = [](const auto &found) { return found && std::ranges::none_of(*found, [](bool one) { return one; }); };
    return none(filled) && none(met);
}

HolesFound<RoundHole> HoleReader::round(const std::vector<std::uint32_t> &faces) const {
    if (faces.empty())
        return {.problem = "Choose the round wall of a hole."};
    HolesFound<RoundHole> result;
    for (const auto face : faces) {
        if (std::ranges::find(leaning_, face) != leaning_.end())
            return {.problem = "This hole does not stand upright on the machine. The bit only goes straight down."};
        const auto *found = wall(face);
        if (!found || found->cone || !is_whole(*found))
            return {.problem = "This is not the wall of a round hole. Choose the round wall of a hole."};
        RoundHole hole{.face = face, .at = found->at, .radius = found->above, .top = found->top, .bottom = found->bottom};
        // Another hole may cross this one: then its wall is in pieces, one below the other. A piece farther down that nobody chose stays.
        const auto belongs = [&](const Wall &one) { return std::ranges::find(faces, one.face) != faces.end() || (one.top > hole.bottom - SAME && one.bottom < hole.top + SAME); };
        for (const auto &one : walls_)
            if (!one.cone && apart(one.at, hole.at) < SAME && std::abs(one.above - hole.radius) < SAME && belongs(one)) {
                hole.top = std::max(hole.top, one.top);
                hole.bottom = std::min(hole.bottom, one.bottom);
            }
        if (std::ranges::any_of(result.holes, [&](const RoundHole &one) { return apart(one.at, hole.at) < SAME && std::abs(one.radius - hole.radius) < SAME; }))
            continue; // the other half of a wall
        hole.apex = hole.bottom;
        hole.mouth = hole.top;
        for (const auto &one : walls_)
            if (one.cone && apart(one.at, hole.at) < SAME && std::abs(one.top - hole.bottom) < SAME && one.below < SAME)
                hole.apex = one.bottom;
            else if (one.cone && apart(one.at, hole.at) < SAME && std::abs(one.bottom - hole.top) < SAME && one.above > one.below)
                hole.mouth = one.top;
        hole.through = hole.apex == hole.bottom && open_below(hole.at, hole.bottom, hole.radius);
        if (!is_free(hole.at, hole.bottom, hole.top, hole.radius, hole.radius, 0))
            return {.problem = "The bit does not get to this hole from above. Turn the part over in another setup to reach it."};
        result.holes.push_back(hole);
    }
    return result;
}

HolesFound<ConeHole> HoleReader::cones(const std::vector<std::uint32_t> &faces) const {
    if (faces.empty())
        return {.problem = "Choose the cone of a countersink."};
    HolesFound<ConeHole> result;
    for (const auto face : faces) {
        const auto *found = wall(face);
        if (!found || !found->cone || !is_whole(*found))
            return {.problem = "This is not a countersink. Choose the cone at the top of a hole."};
        if (found->above < found->below + SAME)
            return {.problem = "This countersink opens downwards. Turn the part over in another setup to reach it."};
        ConeHole hole{.face = face, .at = found->at, .surface = found->top, .radius = found->above, .under = found->below < SAME ? 0 : found->below};
        if (std::ranges::any_of(result.holes, [&](const ConeHole &one) { return apart(one.at, hole.at) < SAME && std::abs(one.surface - hole.surface) < SAME; }))
            continue;
        hole.angle = 2 * std::atan2(found->above - found->below, found->top - found->bottom) * 180 / std::numbers::pi;
        double low = found->bottom;
        for (bool deeper = true; deeper;) {
            deeper = false;
            for (const auto &one : walls_)
                if (!one.cone && apart(one.at, hole.at) < SAME && std::abs(one.top - low) < SAME && one.bottom < low - SAME) {
                    low = one.bottom;
                    deeper = true;
                }
        }
        if (hole.under == 0 || !open_below(hole.at, low, hole.under))
            hole.lowest = low;
        result.holes.push_back(hole);
    }
    return result;
}

} // namespace core::cam
