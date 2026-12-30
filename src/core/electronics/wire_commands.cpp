/**
 * @file
 * The commands that connect on a proto board (R-ELEC-006): a wire, solder bridges, a cut in a strip, and what takes them away again.
 * What a new one joins becomes one net in the circuit; taking one away leaves the circuit as it is, and only `remove_connection`
 * parts a net. Each is one step of undo.
 */
#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/links.h"
#include "core/electronics/wiring.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using json_fields::text_of;

std::vector<std::string> texts_of(const json::Value &args, const char *name) {
    std::vector<std::string> result;
    if (const auto *list = args.member(name))
        for (const auto &one : *list->as<json::Array>())
            result.push_back(*one.as<std::string>());
    return result;
}

const Netlist *circuit_of(const Model &model) { return model.netlist.get(); }

Refusal no_hole(const std::string &name) { return Refusal{"The board has no hole " + name + "."}; }

/**
 * Makes what two holes carry one net (R-ELEC-006 C3), and refuses two nets with given names (C4). `wiring` is that of the layout
 * without what joins them.
 */
std::optional<Refusal> connect(Model &model, Layout &layout, const Wiring &wiring, const std::string &from, const std::string &to, std::string_view what) {
    const auto a = wiring.island_of(from), b = wiring.island_of(to);
    if (!model.netlist || !a || !b || a == b)
        return std::nullopt;
    const auto one = wiring.side_of(*a), other = wiring.side_of(*b);
    auto netlist = *model.netlist;
    if (const auto names = two_names(netlist, one, other))
        return Refusal{"net_name_conflict: " + std::string(what) + " would join " + names->first + " and " + names->second + ". Nothing was changed."};
    const auto joined = join_nets(model, netlist, one, other);
    if (const auto *refused = std::get_if<Refusal>(&joined))
        return *refused;
    if (auto refused = check(netlist))
        return refused;
    if (const auto &[net, gone] = std::get<OneNet>(joined); !gone.empty()) {
        merge_copper(model, gone, net);
        rename_net(layout, gone, net);
    }
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return std::nullopt;
}

/** Why a wire cannot end in a hole. Below, it is soldered to the pad, so a leg may be there; a cut may not. */
std::optional<Refusal> end_refused(const Layout &layout, const Holes &holes, const std::string &hole, bool below) {
    if (!holes.named(hole))
        return no_hole(hole);
    const auto taken = taken_holes(layout);
    const auto found = taken.find(hole);
    if (found == taken.end() || (below && found->second != "a cut"))
        return std::nullopt;
    return Refusal{"hole_used: The hole " + hole + " has " + found->second + " in it already."};
}

std::optional<Refusal> put_wire(Applied &result, Layout &layout, const json::Value &args) {
    Wire wire{.from = text_of(args, "from"), .to = text_of(args, "to"), .bends = texts_of(args, "bends"), .style = text_of(args, "style"), .colour = {}, .net = {}, .below = text_of(args, "side") == "bottom", .unknown = {}};
    if (wire.style.empty())
        wire.style = "flat";
    if (wire.below && !has_underside(layout.type))
        return Refusal{"A " + type_name(layout.type) + " has no pads below to solder a wire to."};
    if (layout.wires.size() >= MOST_ON_LAYOUT)
        return Refusal{"A board has " + std::to_string(MOST_ON_LAYOUT) + " wires at most."};
    const auto wiring = wiring_of(circuit_of(result.model), layout);
    for (const auto &hole : wire.bends)
        if (!wiring.bare.named(hole))
            return no_hole(hole);
    for (const auto &hole : {wire.from, wire.to})
        if (auto refused = end_refused(layout, wiring.bare, hole, wire.below))
            return refused;
    if (wiring.island_of(wire.from) == wiring.island_of(wire.to))
        return Refusal{"already_joined: " + wire.from + " and " + wire.to + " are joined already, so the wire would do nothing."};
    if (auto refused = connect(result.model, layout, wiring, wire.from, wire.to, "This wire"))
        return refused;
    layout.wires.push_back(std::move(wire));
    const auto *netlist = circuit_of(result.model);
    layout.wires.back().net = wiring_of(netlist, layout).nets.back();
    layout.wires.back().colour = wire_colour(netlist ? net_with(*netlist, layout.wires.back().net) : nullptr);
    return std::nullopt;
}

Outcome add_wire(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::proto, "Wire", [&](Applied &result, Layout &layout) { return put_wire(result, layout, args); });
}

/** Whether something goes from one hole to the other, either way. */
template <typename One> auto between(const std::string &from, const std::string &to) {
    return [&from, &to](const One &one) { return (one.from == from && one.to == to) || (one.from == to && one.to == from); };
}

Outcome delete_wire(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::proto, "Wire", [&](Applied &, Layout &layout) -> std::optional<Refusal> {
        const auto from = text_of(args, "from"), to = text_of(args, "to");
        const auto found = std::ranges::find_if(layout.wires, between<Wire>(from, to));
        if (found == layout.wires.end())
            return Refusal{"No wire goes from " + from + " to " + to + "."};
        layout.wires.erase(found);
        return std::nullopt;
    });
}

/** Whether two holes are next to each other in a row or a column. */
bool side_by_side(const Hole &a, const Hole &b) {
    const double across = std::abs(a.at.x - b.at.x), up = std::abs(a.at.y - b.at.y);
    constexpr double close = 0.01;
    return std::abs(across + up - PITCH) < close && std::min(across, up) < close;
}

std::optional<Refusal> put_bridge(Applied &result, Layout &layout, const std::string &from, const std::string &to) {
    const auto wiring = wiring_of(circuit_of(result.model), layout);
    const auto *a = wiring.bare.named(from), *b = wiring.bare.named(to);
    if (!a || !b)
        return no_hole(a ? to : from);
    if (!side_by_side(*a, *b))
        return Refusal{"not_adjacent: Solder reaches only to the next pad in a row or a column, and " + from + " and " + to + " are not next to each other. Use a wire."};
    if (a->group == b->group)
        return Refusal{"already_joined: The board joins " + from + " and " + to + " already."};
    if (auto refused = connect(result.model, layout, wiring, from, to, "This bridge"))
        return refused;
    layout.bridges.push_back({.from = from, .to = to});
    return std::nullopt;
}

/** Two pads switch the bridge between them; more are a trail of solder, which adds the bridges that are missing (R-ELEC-006 C6). */
Outcome solder_bridge(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::proto, "Solder bridge", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        if (layout.type != "perfboard" && layout.type != "buspattern")
            return Refusal{"A " + type_name(layout.type) + (has_underside(layout.type) ? " has strips instead of single pads. Join them with a wire." : " is not soldered. Use a wire.")};
        const auto pads = texts_of(args, "holes");
        if (pads.size() < 2)
            return Refusal{"A solder bridge needs two pads."};
        for (std::size_t i = 0; i + 1 < pads.size(); ++i) {
            const auto found = std::ranges::find_if(layout.bridges, between<Bridge>(pads[i], pads[i + 1]));
            if (found == layout.bridges.end()) {
                if (auto refused = put_bridge(result, layout, pads[i], pads[i + 1]))
                    return refused;
            } else if (pads.size() == 2)
                layout.bridges.erase(found);
        }
        return std::nullopt;
    });
}

/** Switches a cut on or off (R-ELEC-006 C7). A strip that is whole again joins its two parts, as a wire would. */
Outcome cut_strip(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::proto, "Strip cut", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        if (layout.type != "stripboard")
            return Refusal{"A " + type_name(layout.type) + " has no strips to cut."};
        const auto hole = text_of(args, "hole");
        const auto wiring = wiring_of(circuit_of(result.model), layout);
        const auto *at = wiring.bare.named(hole);
        if (!at)
            return no_hole(hole);
        if (std::erase(layout.cuts, hole) == 0) {
            const bool wired_below = std::ranges::any_of(layout.wires, [&](const Wire &wire) { return wire.from == hole || wire.to == hole; });
            const auto taken = taken_holes(layout);
            if (const auto found = taken.find(hole); found != taken.end() || wired_below)
                return Refusal{"hole_used: The hole " + hole + " has " + (found == taken.end() ? "a wire" : found->second) + " in it, so the strip cannot be cut there."};
            layout.cuts.push_back(hole);
            return std::nullopt;
        }
        const auto beside = [&](double way) { // the hole next to it, when the strip goes on there
            const auto *next = wiring.bare.nearest({at->at.x + way, at->at.y}, PITCH / 2);
            return next && std::ranges::find(layout.cuts, next->name) == layout.cuts.end() ? next->name : std::string();
        };
        return connect(result.model, layout, wiring, beside(-PITCH), beside(PITCH), "The whole strip");
    });
}

/** The connection of a net between two of its ends, which are pins, rails or holes. */
const Connection *connection_between(const Wiring &wiring, const std::string &from, const std::string &to) {
    const auto is = [](const Terminal &end, const std::string &name) { return end.what() == name || end.hole == name; };
    const auto found = std::ranges::find_if(wiring.connections, [&](const Connection &one) { return (is(one.from, from) && is(one.to, to)) || (is(one.from, to) && is(one.to, from)); });
    return found == wiring.connections.end() ? nullptr : &*found;
}

/** The ends of a net on the side of `connection.to` when that connection is taken out, or on the other side when that is the smaller. */
std::vector<const Terminal *> leaving(const Wiring &wiring, const Connection &connection) {
    Sets sets(wiring.bare.joined.size());
    for (const auto &one : wiring.connections)
        if (one.net == connection.net && &one != &connection)
            sets.join(one.from.group, one.to.group);
    std::vector<const Terminal *> this_side, other_side;
    for (const auto &one : wiring.terminals)
        if (one.net == connection.net)
            (sets.of(one.group) == sets.of(connection.to.group) ? other_side : this_side).push_back(&one);
    const auto has_rail = [](const auto &ends) { return std::ranges::any_of(ends, [](const Terminal *one) { return one->pin.empty(); }); };
    const bool this_goes = has_rail(this_side) == has_rail(other_side) ? this_side.size() < other_side.size() : has_rail(other_side);
    return this_goes ? this_side : other_side;
}

/** Takes a connection out of the circuit (R-ELEC-006 C8): its net becomes two, and the part with a rail or more pins keeps the name. */
Outcome remove_connection(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::proto, "Connection", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto wiring = wiring_of(circuit_of(before), layout);
        const auto from = text_of(args, "from"), to = text_of(args, "to");
        const auto *connection = connection_between(wiring, from, to);
        if (!connection)
            return Refusal{"The circuit has no connection from " + from + " to " + to + "."};
        auto netlist = *before.netlist;
        const auto net = std::ranges::find(netlist.nets, connection->net, &Net::id);
        std::vector<std::string> pins;
        for (const auto *one : leaving(wiring, *connection))
            if (one->pin.empty())
                layout.rails.erase(one->rail);
            else
                pins.push_back(one->pin);
        std::erase_if(net->pins, [&](const std::string &pin) { return std::ranges::find(pins, pin) != pins.end(); });
        const auto railed = [&](const Layout &one) { return std::ranges::any_of(one.rails, [&](const auto &rail) { return rail.second == net->id; }); };
        const bool on_rail = railed(layout) || std::ranges::any_of(before.layouts, [&](const auto &one) { return one->id != layout.id && railed(*one); });
        if (net->name.empty() && (net->pins.empty() || (net->pins.size() == 1 && !on_rail)))
            netlist.nets.erase(net);
        if (pins.size() > 1) {
            if (netlist.nets.size() >= MOST_NETS)
                return Refusal{"A netlist has " + std::to_string(MOST_NETS) + " nets at most."};
            netlist.nets.push_back({.id = "net-" + project_commands::next_number(result.model, "net"), .name = "", .role = "signal", .pins = std::move(pins), .unknown = {}});
        }
        for (auto &one : result.model.layouts)
            if (auto changed = *one; forget_nets(changed, netlist))
                one = std::make_shared<const Layout>(std::move(changed));
        forget_nets(layout, netlist);
        result.model.netlist = std::make_shared<const Netlist>(std::move(netlist));
        return std::nullopt;
    });
}

} // namespace

std::vector<Command> wire_commands() {
    return {{"add_wire", &add_wire}, {"delete_wire", &delete_wire}, {"solder_bridge", &solder_bridge}, {"cut_strip", &cut_strip}, {"remove_connection", &remove_connection}};
}

} // namespace core::electronics
