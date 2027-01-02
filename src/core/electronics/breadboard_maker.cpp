#include "core/electronics/breadboard_maker.h"

#include "core/electronics/breadboard_wires.h"
#include "core/electronics/legs.h"
#include "core/electronics/netlist.h"
#include "core/electronics/wiring.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using maker::Ground;
using maker::Seat;
using maker::Standings;
using maker::Wired;
using maker::WiringOrder;

Layout empty_layout(int boards) {
    Layout layout;
    layout.type = boards == 0 ? "breadboard-half" : "breadboard-full";
    std::tie(layout.columns, layout.rows) = *fixed_size(layout.type);
    layout.boards = std::max(1, boards);
    return layout;
}

/** One size of breadboard with the parts on it, and the best wiring that was found for it. */
struct Try {
    Layout layout;
    Wired wired;
    std::vector<std::size_t> no_room;
    [[nodiscard]] auto badness() const { return std::tuple(no_room.size(), wired.open, wired.flexible); }
    [[nodiscard]] bool good() const { return badness() == std::tuple(0U, 0U, 0U); }
};

/** Puts the parts into the holes as a member would, through the check of R-ELEC-004; false when one does not go in. */
bool put_parts(const Model &model, const Standings &standings, const std::vector<Seat> &seats, const Ground &ground, Layout &layout) {
    std::vector<std::pair<std::size_t, Placement>> placed;
    for (const auto &seat : seats) {
        const auto &part = standings.parts[seat.part];
        const auto &stand = (*part.stands)[seat.stand];
        const auto hole = [&](const maker::Stand::Leg &leg) { return ground.holes.all[std::size_t(ground.hole(seat.board, leg.row, seat.column + leg.column))].name; };
        Aim aim{.middle = {}, .hole = hole(stand.legs.front()), .to_hole = {}, .rotation = stand.rotation};
        if (stand.legs.size() == 2 && part.bent) {
            aim.to_hole = hole(stand.legs.back());
            aim.rotation.reset();
        }
        auto fitted = fit(model, layout, part.part->designator, aim);
        if (!fitted || !fitted->reason.empty() || !std::ranges::equal(fitted->legs, stand.legs, {}, &Leg::hole, hole))
            return false;
        fitted->placement.spot.reset();
        layout.placements.push_back(std::move(fitted->placement));
    }
    // In the order of the circuit, as a list of the parts shows them.
    std::ranges::stable_sort(layout.placements, {}, [&](const Placement &one) {
        return std::ranges::find(standings.parts, one.part, [](const maker::Standing &part) { return part.part->designator; }) - standings.parts.begin();
    });
    return true;
}

std::optional<Try> try_size(const Model &model, const Standings &standings, int boards, const std::function<bool()> &stop) {
    const auto empty = empty_layout(boards);
    Ground seated(empty);
    std::vector<std::size_t> no_room;
    const auto seats = seat_all(seated, standings, boards == MOST_BOARDS ? &no_room : nullptr, stop);
    auto layout = empty;
    if (seats.empty() || !put_parts(model, standings, seats, seated, layout))
        return std::nullopt;
    std::optional<Try> best;
    for (const WiringOrder &order : {WiringOrder{true, false}, WiringOrder{true, true}, WiringOrder{false, false}, WiringOrder{false, true}}) {
        auto ground = seated;
        const auto wired = wire_all(ground, standings, *model.netlist, order, stop);
        if (stop && stop())
            return std::nullopt;
        Try one{.layout = layout, .wired = wired, .no_room = no_room};
        one.layout.rails = std::move(ground.layout.rails);
        one.layout.wires = std::move(ground.layout.wires);
        if (!best || one.badness() < best->badness())
            best = std::move(one);
        if (best->wired.open == 0 && best->wired.flexible == 0)
            break;
    }
    return best;
}

MadeBreadboard without(std::string problem, std::vector<maker::LeftOut> left_out = {}) { return {.problem = std::move(problem), .layout = {}, .left_out = std::move(left_out)}; }

MadeBreadboard make(const Model &model, const std::function<bool()> &stop) {
    if (!model.netlist || model.netlist->parts.empty())
        return without("The circuit has no parts yet.");
    auto standings = maker::standings_of(model, stop);
    const auto in_order = [&](std::vector<maker::LeftOut> list) {
        std::ranges::stable_sort(list, {}, [&](const maker::LeftOut &one) { return std::ranges::find(model.netlist->parts, one.part, &Part::designator) - model.netlist->parts.begin(); });
        return list;
    };
    if (standings.parts.empty())
        return without("No part of this circuit can stand on a breadboard.", in_order(standings.left_out));
    std::optional<Try> best;
    for (int boards = 0; boards <= MOST_BOARDS && (!best || !best->good()); ++boards) {
        if (stop && stop())
            return without("stopped");
        if (auto one = try_size(model, standings, boards, stop); one && (!best || one->badness() < best->badness()))
            best = std::move(one);
    }
    if (stop && stop())
        return without("stopped");
    if (!best)
        return without("The parts of this circuit found no room on " + std::to_string(MOST_BOARDS) + " full breadboards.", in_order(standings.left_out));
    for (const auto part : best->no_room) {
        const auto &name = standings.parts[part].part->designator;
        standings.left_out.push_back({.part = name, .reason = "no_room", .text = name + " found no room: " + std::to_string(MOST_BOARDS) + " full breadboards are full."});
    }
    MadeBreadboard result{.problem = {}, .layout = std::move(best->layout), .left_out = in_order(std::move(standings.left_out))};
    result.layout.netlist = model.netlist->id;
    // What counts is what the board really joins, not what was meant.
    const auto wiring = wiring_of(model.netlist.get(), result.layout);
    if (!wiring.extras.empty())
        return without("HackCAD could not wire this circuit safely: the breadboard would join " + wiring.extras.front().one + " and " + wiring.extras.front().other + ".", result.left_out);
    result.unmade = std::size_t(std::ranges::count(wiring.connections, false, &Connection::made));
    result.flexible = best->wired.flexible;
    return result;
}

/** The last breadboard that was made, for the circuit and the library parts that it was made of. */
struct Remembered {
    std::mutex lock;
    std::shared_ptr<const Netlist> netlist;
    decltype(Model::library) library;
    MadeBreadboard made;
};

Remembered &remembered() {
    static Remembered one;
    return one;
}

} // namespace

MadeBreadboard make_breadboard(const Model &model, const std::function<bool()> &stop) {
    auto &last = remembered();
    {
        const std::scoped_lock hold(last.lock);
        if (model.netlist && last.netlist == model.netlist && last.library == model.library)
            return last.made;
    }
    auto made = make(model, stop);
    if (stop && stop())
        return made;
    const std::scoped_lock hold(last.lock);
    last.netlist = model.netlist;
    last.library = model.library;
    last.made = made;
    return made;
}

const Layout *breadboard_of(const Model &model) {
    for (const auto &layout : model.layouts | std::views::reverse)
        if (has_gap(layout->type) && layout->type != "buspattern")
            return layout.get();
    return nullptr;
}

} // namespace core::electronics
