/**
 * @file
 * The commands of a proto board (R-ELEC-003, R-ELEC-004): how a new one begins, parts put into its holes, the net on a power rail, and
 * taking a board away. Each is one step of undo.
 */
#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/holes.h"
#include "core/electronics/legs.h"
#include "core/electronics/netlist.h"
#include "core/json_fields.h"

#include <algorithm>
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
using json_fields::number_of;
using json_fields::text_of;

/** The net of a role with the most pins, the older one when two have as many; null when there is none (R-ELEC-003 C7). */
const Net *largest(const Netlist &netlist, std::string_view role) {
    const Net *best = nullptr;
    for (const auto &net : netlist.nets)
        if (net.role == role && (!best || net.pins.size() > best->pins.size()))
            best = &net;
    return best;
}

/** Gives a rail without a net that of the first leg in it (R-ELEC-003 C7). */
void name_rails(const Model &model, Layout &layout, const Placement &placed) {
    if (!has_rails(layout.type))
        return;
    for (const auto &[pin, hole] : placed.holes) {
        const auto rail = rail_of(hole);
        const auto *net = rail.empty() ? nullptr : net_of(*model.netlist, placed.part + "." + pin);
        if (net)
            layout.rails.emplace(rail, net->id);
    }
}

/** Where the arguments want the part: the holes they name, or, only turned, around its middle. */
std::variant<Aim, Refusal> aim_of(const Model &model, const Layout &layout, const std::string &designator, const json::Value &args) {
    Aim aim{.middle = {}, .hole = text_of(args, "hole"), .to_hole = text_of(args, "to_hole"), .rotation = {}};
    if (args.member("rotation"))
        aim.rotation = number_of(args, "rotation", 0);
    if (!aim.hole.empty())
        return aim;
    const auto now = std::ranges::find(layout.placements, designator, &Placement::part);
    if (now == layout.placements.end())
        return Refusal{designator + " is not on the board yet: name the hole of its first leg as `args.hole`."};
    aim.middle = with_spot(model, holes_of(layout), *now).spot->at;
    return aim;
}

Outcome place_in_holes(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::proto, "Board", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto taken = part_to_place(result, args);
        if (const auto *refused = std::get_if<Refusal>(&taken))
            return *refused;
        const auto &designator = std::get<std::string>(taken);
        result.name = designator;
        const auto aim = aim_of(result.model, layout, designator, args);
        if (const auto *refused = std::get_if<Refusal>(&aim))
            return *refused;
        auto fitted = fit(result.model, layout, designator, std::get<Aim>(aim));
        if (!fitted)
            return Refusal{designator + " has no legs that HackCAD knows."};
        if (!fitted->reason.empty())
            return Refusal{fitted->reason + ": " + fitted->text};
        fitted->placement.spot.reset();
        name_rails(result.model, layout, fitted->placement);
        const auto now = std::ranges::find(layout.placements, designator, &Placement::part);
        if (now == layout.placements.end())
            layout.placements.push_back(std::move(fitted->placement));
        else
            *now = std::move(fitted->placement);
        return std::nullopt;
    });
}

Outcome set_rail_net(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::proto, "Power rail", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        if (!has_rails(layout.type))
            return Refusal{"A " + type_name(layout.type) + " has no power rails."};
        const auto rail = text_of(args, "rail"), net = text_of(args, "net");
        if (net.empty()) {
            layout.rails.erase(rail);
            return std::nullopt;
        }
        if (!result.model.netlist || std::ranges::find(result.model.netlist->nets, net, &Net::id) == result.model.netlist->nets.end())
            return project_commands::unknown("net", net);
        layout.rails[rail] = net;
        return std::nullopt;
    });
}

/** Takes a proto board away; the circuit and its other boards stay. A milled board goes with its body. */
Outcome delete_layout(const Model &before, const json::Value &args) {
    const auto id = text_of(args, "layout");
    const auto *layout = layout_named(before, id);
    if (!layout)
        return project_commands::unknown("layout", id);
    if (!is_proto_board(layout->type))
        return Refusal{"A milled board is deleted with its part."};
    Applied result{before, type_name(layout->type)};
    std::erase_if(result.model.layouts, [&](const auto &one) { return one->id == id; });
    return result;
}

} // namespace

std::optional<Refusal> begin_proto(const Model &model, Layout &layout, const json::Value &args) {
    if (const auto size = fixed_size(layout.type)) {
        layout.columns = size->first;
        layout.rows = size->second;
    } else {
        const bool strips = has_gap(layout.type); // a bus-pattern board has the rows of a breadboard
        const double columns = number_of(args, "columns", 0), rows = strips ? 1 : number_of(args, "rows", 0);
        if (!args.member("columns") || (!strips && !args.member("rows")))
            return Refusal{"A " + type_name(layout.type) + (strips ? " needs `args.columns`." : " needs `args.columns` and `args.rows`.")};
        if (columns < 1 || columns > MOST_PROTO || rows < 1 || rows > MOST_PROTO)
            return Refusal{"size_out_of_range: A " + type_name(layout.type) + " has 1 to " + std::to_string(MOST_PROTO) + (strips ? " columns." : " columns and rows.")};
        layout.columns = int(columns);
        layout.rows = strips ? fixed_size("breadboard-half")->second : int(rows);
    }
    if (!has_rails(layout.type) || !model.netlist)
        return std::nullopt;
    if (const auto *supply = largest(*model.netlist, "supply"))
        layout.rails.emplace("+", supply->id);
    if (const auto *ground = largest(*model.netlist, "ground"))
        layout.rails.emplace("-", ground->id);
    return std::nullopt;
}

std::vector<Command> proto_commands() { return {{"place_in_holes", &place_in_holes}, {"set_rail_net", &set_rail_net}, {"delete_layout", &delete_layout}}; }

} // namespace core::electronics
