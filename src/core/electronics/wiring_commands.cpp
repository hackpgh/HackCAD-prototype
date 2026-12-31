/**
 * @file
 * The commands of the wiring list (R-ELEC-031): a wire from pin to pin, a wire taken away, and a length typed by hand.
 */
#include "core/electronics/loose_wires.h"

#include "core/electronics/boards.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/pins.h"
#include "core/electronics/wire_list.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using json_fields::text_of;

/** Whether a wire goes between two pins, whichever way round. */
template <typename Wire> bool joins(const Wire &wire, const std::string &one, const std::string &other) {
    return (wire.from == one && wire.to == other) || (wire.from == other && wire.to == one);
}

std::string between(const std::string &from, const std::string &to) { return from + " to " + to; }

Outcome connect_wire(const Model &before, const json::Value &args) {
    const auto from = text_of(args, "from"), to = text_of(args, "to");
    Applied result{before, between(from, to)};
    adopt_parts(result.model);
    auto made = add_wire_between(result.model, from, to, text_of(args, "keep"));
    if (auto *refused = std::get_if<Refusal>(&made))
        return *refused;
    if (std::get<bool>(made))
        result.notices.push_back("Both pins are on one board, so the connection belongs on that board and not in the wiring list.");
    if (auto refused = pins_refused(PinBook(result.model), from, to))
        return *refused;
    return result;
}

/** The row of the list between two pins of `args`. */
struct Row {
    std::vector<WireRow> rows;
    std::size_t place = 0;
};
std::variant<Row, Refusal> row_of(const Model &model, const std::string &from, const std::string &to) {
    PinPlaces places(model);
    Row row{.rows = loose_wires(model, places)};
    const auto found = std::ranges::find_if(row.rows, [&](const WireRow &one) { return joins(one, from, to); });
    if (found == row.rows.end())
        return Refusal{"The wiring list has no wire from " + between(from, to) + "."};
    row.place = static_cast<std::size_t>(found - row.rows.begin());
    return row;
}

/** Changes the row between the two pins of `args`: `change` gets the project, the row and its pins. */
template <typename Change> Outcome with_row(const Model &before, const json::Value &args, const Change &change) {
    const auto from = text_of(args, "from"), to = text_of(args, "to");
    Applied result{before, between(from, to)};
    adopt_parts(result.model);
    const auto found = row_of(result.model, from, to);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    return change(std::move(result), std::get<Row>(found), from, to);
}

Outcome delete_loose_wire(Applied result, const Row &row, const std::string &from, const std::string &to) {
    const auto &[rows, place] = row;
    const auto leaving = beyond(result.model, rows, place);
    auto netlist = *result.model.netlist;
    // The others that nobody drew are drawn from now on: else the list would find another way for the same pins.
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (i != place && !rows[i].drawn && rows[i].net == rows[place].net)
            netlist.wires.push_back({.from = rows[i].from, .to = rows[i].to, .length = {}});
    std::erase_if(netlist.wires, [&](const LooseWire &wire) { return joins(wire, from, to); });
    if (auto refused = take_off_net(result.model, netlist, rows[place].net, leaving))
        return *refused;
    return keep_netlist(std::move(result), std::move(netlist));
}

Outcome set_wire_length(Applied result, const std::string &from, const std::string &to, std::optional<double> length) {
    auto netlist = *result.model.netlist;
    const auto wire = std::ranges::find_if(netlist.wires, [&](const LooseWire &one) { return joins(one, from, to); });
    if (wire != netlist.wires.end())
        wire->length = length;
    else if (length)
        netlist.wires.push_back({.from = from, .to = to, .length = length});
    return keep_netlist(std::move(result), std::move(netlist));
}

} // namespace

std::variant<bool, Refusal> add_wire_between(Model &model, const std::string &from, const std::string &to, const std::string &keep, Draw draw) {
    auto netlist = netlist_to_change(model);
    const auto drawn = [&] { return std::ranges::any_of(netlist.wires, [&](const LooseWire &wire) { return joins(wire, from, to); }); };
    const auto *net = net_of(netlist, from);
    const bool joined = net && from != to && net == net_of(netlist, to);
    if (joined && drawn())
        return Refusal{"There is a wire from " + between(from, to) + " already."};
    if (!joined)
        if (const auto made = connect(model, netlist, from, to, keep); const auto *refused = std::get_if<Refusal>(&made))
            return *refused;
    PinPlaces places(model);
    const auto on = places.layout_of(std::string(designator_of(from)));
    const bool board = !on.empty() && on == places.layout_of(std::string(designator_of(to)));
    if (board && joined)
        return Refusal{from + " and " + to + " are connected already, on a board."};
    const auto placed = [&](const std::string &pin) { return places.of(pin) || !places.layout_of(std::string(designator_of(pin))).empty(); };
    if (!board && (draw == Draw::always || !placed(from) || !placed(to)))
        netlist.wires.push_back({.from = from, .to = to, .length = {}});
    auto kept = keep_netlist(Applied{std::move(model), ""}, std::move(netlist));
    if (const auto *refused = std::get_if<Refusal>(&kept))
        return *refused;
    model = std::move(std::get<Applied>(kept).model);
    return board;
}

std::vector<Command> wiring_commands() {
    const auto remove = [](const Model &before, const json::Value &args) { return with_row(before, args, delete_loose_wire); };
    const auto measure = [](const Model &before, const json::Value &args) {
        return with_row(before, args, [&](Applied result, const Row &, const std::string &from, const std::string &to) {
            const auto *typed = args.member("length")->as<double>();
            return set_wire_length(std::move(result), from, to, typed ? std::optional(*typed) : std::nullopt);
        });
    };
    return {{"connect_wire", &connect_wire}, {"delete_loose_wire", remove}, {"set_wire_length", measure}};
}

} // namespace core::electronics
