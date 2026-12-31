#include "core/assembly/placing_states.h"

#include "core/assembly/instance.h"
#include "core/assembly/mates.h"
#include "core/assembly/placing_rules.h"
#include "core/assembly/scene.h"
#include "core/assembly/shelf_parts.h"
#include "core/assembly/solver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using core::Model;

/** How a body is looked at: to the right, up and out of the plane that it is positioned on, about the point that it is positioned by. */
struct Look {
    solver::Seen seen{.centre = {}};
    bool planar = false;
};
Look look_at(const Model &model, const std::string &parent, const std::string &body, const kernel::Motion &at) {
    if (const auto by = held_by(model, parent, body)) {
        const auto &placing = *by->placing;
        if (const auto stands = stands_in(model, parent, placing.ends[placing.base()].end.place)) {
            const auto plane = motion_of(placing.plane);
            Look look{.seen = {.centre = by->at}, .planar = true};
            for (std::size_t axis = 0; axis < 3; ++axis)
                look.seen.axes[axis] = kernel::turned_by(*stands, column(plane, axis));
            return look;
        }
    }
    return {.seen = {.centre = at.shift, .axes = {{{1, 0, 0}, {0, 0, 1}, {0, 1, 0}}}}, .planar = false};
}

std::string named(const solver::FreeWay &way, const Look &look) {
    const auto lies = [&](std::size_t axis) { return std::abs(dot(way.way, look.seen.axes[axis])) > 1 - 1e-6; };
    if (way.turns)
        return !look.planar || lies(2) ? "turn" : "tilt";
    constexpr std::array<const char *, 3> NAMES{"left-right", "up-down", "in-out"};
    for (std::size_t axis = 0; axis < 3; ++axis)
        if (lies(axis))
            return NAMES[axis];
    return "slanting";
}

std::string said(const std::string &way) {
    constexpr std::array<std::array<const char *, 2>, 6> WORDS{{{"left-right", "slide left and right"},
                                                                 {"up-down", "slide up and down"},
                                                                 {"in-out", "slide in and out"},
                                                                 {"slanting", "slide at a slant"},
                                                                 {"turn", "turn"},
                                                                 {"tilt", "tilt"}}};
    const auto found = std::ranges::find_if(WORDS, [&](const auto &one) { return way == one[0]; });
    return found == WORDS.end() ? way : (*found)[1];
}

} // namespace

std::vector<Stand> states(const Model &model, const std::string &parent) {
    const auto there = held(model, parent);
    std::vector<Look> looks;
    std::vector<solver::Seen> seen;
    for (std::size_t i = 0; i < there.bodies.size(); ++i) {
        looks.push_back(look_at(model, parent, there.bodies[i], there.assembly.bodies[i]));
        seen.push_back(looks.back().seen);
    }
    const auto ways = solver::free_ways(there.assembly, seen);
    const auto roots = solver::roots(there.assembly);
    std::vector<Stand> all;
    for (std::size_t i = 0; i < there.bodies.size(); ++i) {
        Stand stand{.instance = there.bodies[i]};
        if (i == there.assembly.still)
            stand.state = State::placed;
        else if (roots[i] != i && ways[i].size() < 6)
            stand.state = ways[i].empty() ? State::placed : State::partly;
        if (stand.state == State::partly)
            for (const auto &way : ways[i])
                stand.ways.push_back({.name = named(way, looks[i]), .turns = way.turns, .way = way.way, .through = way.through});
        all.push_back(std::move(stand));
    }
    return all;
}

std::string_view name_of(State state) { return state == State::placed ? "placed" : state == State::partly ? "partly" : "free"; }

std::string words(const Stand &stand) {
    if (stand.state != State::partly)
        return stand.state == State::placed ? "Placed" : "Free";
    std::vector<std::string> can;
    for (const auto &way : stand.ways)
        if (const auto its = said(way.name); std::ranges::find(can, its) == can.end())
            can.push_back(its);
    std::string text = "Partly placed: can ";
    for (std::size_t i = 0; i < can.size(); ++i)
        text += (i == 0 ? "" : i + 1 < can.size() ? ", " : i == 1 ? " and " : ", and ") + can[i];
    return text;
}

} // namespace assembly
