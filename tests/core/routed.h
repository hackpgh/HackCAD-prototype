// A milled board that is routed by itself, for the tests that need every connection made and care little how: each airwire becomes a
// trace on the first side where a way is free, found step by step on a grid.
#pragma once

#include "core/electronics/board.h"
#include "core/electronics/boards.h"
#include "core/electronics/copper.h"
#include "core/electronics/placed.h"
#include "core/model.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "commands.h"

namespace routed {

inline constexpr double STEP = 0.635, WIDTH = 0.4, FREE = 0.21;

/** The corners of a way between two places that touches no other net; nothing when there is none on that side. */
inline std::optional<std::vector<kernel::Point2>> way(const core::electronics::Layout &layout, const std::vector<core::electronics::Copper> &copper,
                                                      const core::electronics::Airwire &wire, bool top) {
    using Cell = std::pair<int, int>;
    const auto cell = [](kernel::Point2 at) { return Cell(int(std::lround(at.x / STEP)), int(std::lround(at.y / STEP))); };
    const auto place = [](Cell at) { return kernel::Point2{at.first * STEP, at.second * STEP}; };
    const auto is_free = [&](Cell from, Cell to) {
        const auto end = place(to);
        if (std::abs(end.x) > layout.width / 2 - 1 || std::abs(end.y) > layout.height / 2 - 1)
            return false;
        const core::electronics::Flat piece{{place(from), end}, WIDTH / 2};
        return std::ranges::none_of(copper, [&](const auto &one) {
            return (top ? one.top : one.bottom) && one.net != wire.net &&
                   std::ranges::any_of(one.shapes, [&](const auto &shape) { return core::electronics::distance(piece, shape) < FREE; });
        });
    };
    const auto start = cell(*wire.start), goal = cell(*wire.end);
    std::map<Cell, Cell> before{{start, start}};
    for (std::deque<Cell> next{start}; !next.empty() && !before.contains(goal); next.pop_front())
        for (const auto &[x, y] : {Cell(1, 0), Cell(-1, 0), Cell(0, 1), Cell(0, -1)})
            if (const Cell to{next.front().first + x, next.front().second + y}; !before.contains(to) && is_free(next.front(), to)) {
                before.emplace(to, next.front());
                next.push_back(to);
            }
    if (!before.contains(goal))
        return std::nullopt;
    std::vector<kernel::Point2> corners{*wire.end};
    const auto turns = [](Cell a, Cell b, Cell c) { return (b.first - a.first) * (c.second - b.second) != (b.second - a.second) * (c.first - b.first); };
    Cell last = goal;
    for (auto at = goal; at != start; at = before.at(at)) {
        if (at == goal || turns(last, at, before.at(at)))
            corners.push_back(place(at));
        last = at;
    }
    corners.push_back(place(start));
    corners.push_back(*wire.start);
    return corners;
}

/** The command that makes the first connection that is open on a milled board; empty when none is left, or none can be made. */
inline std::string next_trace(const core::Model &model, const core::electronics::Layout &layout) {
    const auto parts = core::electronics::placed_parts(model, layout);
    const auto copper = core::electronics::copper_of(layout, parts);
    for (const auto &wire : core::electronics::differences(model, parts, copper).open)
        for (const bool top : {false, true})
            if (const auto corners = wire.start ? way(layout, copper, wire, top) : std::nullopt) {
                std::string points;
                for (const auto &one : *corners)
                    points += (points.empty() ? "[" : ",[") + std::to_string(one.x) + "," + std::to_string(one.y) + "]";
                return commands::make("add_trace", R"({"layout":")" + layout.id + R"(","layer":")" + (top ? "top" : "bottom") + R"(","width":)" + std::to_string(WIDTH) +
                                                       R"(,"points":[)" + points + "]}");
            }
    return {};
}

} // namespace routed
