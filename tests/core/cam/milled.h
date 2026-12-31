// Sweeps a flat bit along a path through a blank of small squares, and says what is left and what went wrong on the way.
#pragma once

#include "core/cam/path.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace milled {

using core::cam::Motion;
using core::cam::Path;
using core::cutting::Point;

struct Blank {
    Point low;
    double cell = 0.25, top = 0;
    int wide = 0, high = 0;
    std::vector<double> heights;

    Blank(Point low, Point high_corner, double top)
        : low(low), top(top), wide(static_cast<int>((high_corner.x - low.x) / cell) + 1), high(static_cast<int>((high_corner.y - low.y) / cell) + 1), heights(static_cast<std::size_t>(wide * high), top) {}

    Point middle(int x, int y) const { return {low.x + (x + 0.5) * cell, low.y + (y + 0.5) * cell}; }
    double height(int x, int y) const { return heights[static_cast<std::size_t>(y * wide + x)]; }
    double height(Point p) const { return height(static_cast<int>((p.x - low.x) / cell), static_cast<int>((p.y - low.y) / cell)); }

    /** Lowers all under the bit, and returns how much was taken off at most. */
    double cut(Point at, double radius, double z) {
        double most = 0;
        const auto column = [&](double x) { return static_cast<int>(std::floor((x - low.x) / cell)); };
        const auto row = [&](double y) { return static_cast<int>(std::floor((y - low.y) / cell)); };
        for (int y = std::max(0, row(at.y - radius)); y <= std::min(high - 1, row(at.y + radius)); ++y)
            for (int x = std::max(0, column(at.x - radius)); x <= std::min(wide - 1, column(at.x + radius)); ++x) {
                auto &height = heights[static_cast<std::size_t>(y * wide + x)];
                const double off = apart(middle(x, y), at);
                if (height > z && off < radius) {
                    // The steps along a bend leave slivers at the edge that a real bit does not.
                    if (off < radius - 0.05)
                        most = std::max(most, height - z);
                    height = z;
                }
            }
        return most;
    }
};

/** What the bit did on its way. */
struct Seen {
    double deepest = 0;        ///< The most that was taken off at once.
    double rapid = 0;          ///< Material that a move through the air met; must be 0.
    double plunged = 0;        ///< Material that a move straight down met.
    double steepest = 0;       ///< Of the ramps, in degrees.
    double lowest = 1e300;
};

/** Calls `at(p, z)` along all moves, no more than `step` apart. */
template <class At> void walk(const Path &path, double step, const At &at) {
    for (std::size_t i = 1; i < path.moves.size(); ++i) {
        const auto &from = path.moves[i - 1], &move = path.moves[i];
        const auto piece = move.sweep != 0 ? core::cutting::arc(move.centre, apart(move.centre, from.to), std::atan2(from.to.y - move.centre.y, from.to.x - move.centre.x), move.sweep) : core::cutting::line(from.to, move.to);
        const double length = std::max(core::cam::length_of(piece), std::abs(move.z - from.z));
        const int parts = std::max(1, static_cast<int>(std::ceil(length / step)));
        for (int part = 1; part <= parts; ++part) {
            const double t = static_cast<double>(part) / parts;
            at(move, core::cutting::at(piece, t), from.z + (move.z - from.z) * t);
        }
    }
}

inline Seen mill(Blank &blank, const Path &path, double radius) {
    Seen seen;
    walk(path, 0.2, [&](const core::cam::Move &move, Point p, double z) {
        const double off = blank.cut(p, radius, z);
        seen.deepest = std::max(seen.deepest, off);
        if (move.motion == Motion::rapid)
            seen.rapid = std::max(seen.rapid, off);
        if (move.motion == Motion::plunge)
            seen.plunged = std::max(seen.plunged, off);
        seen.lowest = std::min(seen.lowest, z);
    });
    for (std::size_t i = 1; i < path.moves.size(); ++i) {
        const auto &from = path.moves[i - 1], &move = path.moves[i];
        if (move.motion != Motion::ramp && move.motion != Motion::cut)
            continue;
        const double length = move.sweep != 0 ? std::abs(move.sweep) * apart(move.centre, from.to) : apart(from.to, move.to);
        seen.steepest = std::max(seen.steepest, std::atan2(std::abs(move.z - from.z), length) * 180 / std::numbers::pi);
    }
    return seen;
}

/** How near the middle of the bit comes to the edge of a room, below the top of the blank. */
inline double nearest_to(const core::cam::Space &room, const Path &path, double top) {
    double result = 1e300;
    walk(path, 0.1, [&](const core::cam::Move &, Point p, double z) {
        if (z < top - 1e-9)
            result = std::min(result, room.holds(p) ? room.nearest(p).distance : -room.nearest(p).distance);
    });
    return result;
}

} // namespace milled
