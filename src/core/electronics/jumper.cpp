#include "core/electronics/jumper.h"

#include "core/electronics/board_features.h"
#include "core/electronics/layout.h"
#include "core/model.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

constexpr double WIRE_COVER = 0.5; ///< Half of what a wire covers of the board: that of a 22 AWG wire, and a little room.
constexpr double ROUNDING = 1e-6;
constexpr const char *RESISTOR = "resistor"; ///< The library part that takes the place of a wire.

} // namespace

double length_of(const Jumper &jumper) { return std::hypot(jumper.to.x - jumper.from.x, jumper.to.y - jumper.from.y); }

int steps_of(const Jumper &jumper) { return int(std::lround(length_of(jumper) / JUMPER_STEP)); }

std::vector<Via> rings_of(const Board &board) {
    auto rings = board.vias;
    for (const auto &jumper : board.jumpers)
        for (const auto &[end, at] : {std::pair(".1", jumper.from), std::pair(".2", jumper.to)})
            rings.push_back({.id = jumper.id + end, .net = jumper.net, .at = at, .drill = jumper.drill, .size = jumper.size});
    return rings;
}

std::vector<std::pair<std::size_t, std::size_t>> wired_pads(const std::vector<Copper> &copper) {
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    for (std::size_t i = 1; i < copper.size(); ++i) // copper_of() lists the two pads one after the other
        if (copper[i].kind == Copper::Kind::via && !copper[i].part.empty() && copper[i].part == copper[i - 1].part && copper[i - 1].kind == Copper::Kind::via)
            pairs.emplace_back(i - 1, i);
    return pairs;
}

const Jumper *jumper_named(const Board &board, const std::string &item) {
    const auto found = std::find_if(board.jumpers.begin(), board.jumpers.end(),
                                    [&](const Jumper &one) { return item == one.id || item == one.id + ".1" || item == one.id + ".2"; });
    return found == board.jumpers.end() ? nullptr : &*found;
}

const library::Electronic &resistor_part() { return *library::find_part(library::builtin_library(), RESISTOR)->electronic; }

bool spans_resistor(double length) {
    const auto &leads = *resistor_part().leads;
    return length > leads.shortest - ROUNDING && length < leads.longest + ROUNDING;
}

Flat wire_of(const Jumper &jumper) {
    const double length = std::max(length_of(jumper), 1e-9);
    const double half = jumper.resistor ? std::abs(resistor_part().outline.front().y) : WIRE_COVER;
    const double across_x = -(jumper.to.y - jumper.from.y) / length * half, across_y = (jumper.to.x - jumper.from.x) / length * half;
    return {{{jumper.from.x - across_x, jumper.from.y - across_y},
             {jumper.to.x - across_x, jumper.to.y - across_y},
             {jumper.to.x + across_x, jumper.to.y + across_y},
             {jumper.from.x + across_x, jumper.from.y + across_y}},
            0};
}

bool wires_on_top(const Layout &layout) {
    return layout.placements.empty() || std::any_of(layout.placements.begin(), layout.placements.end(), [](const Placement &one) { return one.spot && one.spot->top; });
}

void follow_jumpers(Model &model, const Layout &before, const Layout &after) {
    for (const auto &old : before.board.jumpers)
        if (!jumper_named(after.board, old.id))
            erase_features(model, [&](const Feature &one) { return belongs(one, "board_component", after.id, old.id); });
    const auto is_board = [&](const auto &part) { return std::ranges::any_of(part->features, [&](const auto &one) { return belongs(*one, "board", after.id); }); };
    const auto place = std::ranges::find_if(model.parts, is_board);
    if (place == model.parts.end())
        return;
    const auto index = std::size_t(place - model.parts.begin());
    for (const auto &jumper : after.board.jumpers)
        if (!has_feature(model, [&](const Feature &one) { return belongs(one, "board_component", after.id, jumper.id); }))
            project_commands::append(model, index,
                                     {"board_component-" + project_commands::next_number(model, "board_component"), "board_component",
                                      project_commands::free_name(model, jumper.id + (jumper.resistor ? " 0 Ω resistor" : " jumper")),
                                      json::Object{{"layout", {after.id}}, {"part", {jumper.id}}}});
}

std::string free_for_part(const Model &model, const Netlist &netlist, const std::string &prefix) {
    auto with_jumpers = netlist;
    for (const auto &layout : model.layouts)
        for (const auto &jumper : layout->board.jumpers)
        {
            Part taken;
            taken.designator = jumper.id;
            with_jumpers.parts.push_back(std::move(taken));
        }
    return free_designator(with_jumpers, prefix);
}

std::string free_jumper(const Model &model, const std::string &prefix) { return free_for_part(model, model.netlist ? *model.netlist : Netlist{}, prefix); }

} // namespace core::electronics
