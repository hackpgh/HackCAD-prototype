/**
 * @file
 * The commands of the module `electronics` (A-ELEC-1, R-ELEC-001): the first layout or part makes the project's netlist (C1),
 * parts are numbered with their prefix (C4), and nets are added, grown and merged (C6), never two named ones silently (C7).
 */
#include "core/electronics/module.h"

#include "core/electronics/boards.h"
#include "core/electronics/cables.h"
#include "core/electronics/case_commands.h"
#include "core/electronics/cutout_commands.h"
#include "core/electronics/enclosure_commands.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/jumper.h"
#include "core/electronics/layout.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/module_commands.h"
#include "core/electronics/netlist.h"
#include "core/json_fields.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <set>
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

} // namespace

std::variant<Applied, Refusal> add_layout(const Model &before, const json::Value &args) {
    Applied result{before, ""};
    Layout layout;
    layout.type = text_of(args, "type");
    if (is_proto_board(layout.type)) {
        if (auto refused = begin_proto(before, layout, args))
            return *refused;
    } else {
        layout.id = "layout-" + project_commands::next_number(result.model, "layout");
        if (auto refused = begin_board(result.model, layout, args))
            return *refused;
    }
    if (before.layouts.size() >= MOST_LAYOUTS)
        return Refusal{"A project has " + std::to_string(MOST_LAYOUTS) + " layouts at most."};
    auto netlist = netlist_to_change(result.model);
    if (layout.id.empty())
        layout.id = "layout-" + project_commands::next_number(result.model, "layout");
    layout.netlist = netlist.id;
    result.name = type_name(layout.type);
    result.model.layouts.push_back(std::make_shared<const Layout>(std::move(layout)));
    return keep_netlist(std::move(result), std::move(netlist));
}

namespace {

Outcome add_electronic_part(const Model &before, const json::Value &args) {
    Applied result{before, ""};
    auto netlist = netlist_to_change(result.model);
    const auto prefix = text_of(args, "prefix");
    if (auto problem = prefix_problem(prefix))
        return Refusal{"`args.prefix`: " + *problem};
    if (netlist.parts.size() >= MOST_PARTS)
        return Refusal{"A netlist has " + std::to_string(MOST_PARTS) + " parts at most."};
    const auto pins = args.member("pins")->as<json::Array>();
    if (pins->size() > MOST_PINS)
        return Refusal{"A part has " + std::to_string(MOST_PINS) + " pins at most."};
    Part part{.designator = free_for_part(before, netlist, prefix),
              .prefix = prefix,
              .library = text_of(args, "library"),
              .value = text_of(args, "value"),
              .pins = pins_of(args.member("pins")),
              .ratings = ratings_of(args.member("ratings")),
              .unknown = {}};
    result.name = part.designator;
    netlist.parts.push_back(std::move(part));
    return keep_netlist(std::move(result), std::move(netlist));
}

/** Writes another value on a part, such as 220 Ω for 10 kΩ; its nets and places stay (R-ELEC-004 C8). */
Outcome set_part_value(const Model &before, const json::Value &args) {
    const auto designator = text_of(args, "part");
    if (!before.netlist || !part_named(*before.netlist, designator))
        return project_commands::unknown("part", designator);
    Applied result{before, designator};
    auto netlist = *before.netlist;
    for (auto &part : netlist.parts)
        if (part.designator == designator)
            part.value = text_of(args, "value");
    return keep_netlist(std::move(result), std::move(netlist));
}

Outcome delete_electronic_part(const Model &before, const json::Value &args) {
    const auto designator = text_of(args, "part");
    if (!before.netlist || !part_named(*before.netlist, designator))
        return project_commands::unknown("part", designator);
    if (const auto &body = part_named(*before.netlist, designator)->body; !body.empty())
        return Refusal{designator + " is a part of the model. Delete it there, and it leaves the circuit too."};
    Applied result{before, designator};
    auto netlist = *before.netlist;
    erase_part(netlist, designator);
    forget_part(result.model, netlist, designator);
    return keep_netlist(std::move(result), std::move(netlist));
}

/** Why a pin cannot go onto a net: it is no pin of a part, or it is on a net already. */
std::optional<Refusal> pin_refused(const Netlist &netlist, const std::string &pin) {
    if (!has_pin(netlist, pin))
        return Refusal{"`" + pin + "` is no pin of a part in the netlist."};
    if (const auto *net = net_of(netlist, pin))
        return Refusal{"The pin " + pin + " is already on the net " + shown_name(*net) +
                       "; a pin is on one net at most, and connect_pins joins two nets."};
    return std::nullopt;
}

std::optional<Refusal> name_refused(const Netlist &netlist, const std::string &name) {
    if (name.size() > LONGEST_NAME)
        return Refusal{"A net name has " + std::to_string(LONGEST_NAME) + " bytes at most."};
    if (!name.empty() && std::any_of(netlist.nets.begin(), netlist.nets.end(), [&](const Net &net) { return net.name == name; }))
        return Refusal{"The netlist has a net named " + name + " already."};
    return std::nullopt;
}

Outcome add_net(const Model &before, const json::Value &args) {
    Applied result{before, ""};
    adopt_parts(result.model);
    auto netlist = netlist_to_change(result.model);
    Net net{.id = "", .name = text_of(args, "name"), .role = text_of(args, "role"), .pins = {}, .unknown = {}};
    if (net.role.empty())
        net.role = "signal";
    if (auto refused = name_refused(netlist, net.name))
        return *refused;
    if (const auto *pins = args.member("pins"))
        for (const auto &one : *pins->as<json::Array>()) {
            const auto pin = *one.as<std::string>();
            if (auto refused = pin_refused(netlist, pin))
                return *refused;
            if (std::find(net.pins.begin(), net.pins.end(), pin) != net.pins.end())
                return Refusal{"`args.pins` has " + pin + " twice."};
            net.pins.push_back(pin);
        }
    if (net.name.empty() && net.pins.empty())
        return Refusal{"A net without a name needs a pin."};
    if (netlist.nets.size() >= MOST_NETS)
        return Refusal{"A netlist has " + std::to_string(MOST_NETS) + " nets at most."};
    net.id = "net-" + project_commands::next_number(result.model, "net");
    result.name = shown_name(net);
    netlist.nets.push_back(std::move(net));
    return keep_netlist(std::move(result), std::move(netlist));
}

Outcome add_to_net(const Model &before, const json::Value &args) {
    const auto id = text_of(args, "net"), pin = text_of(args, "pin");
    const auto found = before.netlist ? std::find_if(before.netlist->nets.begin(), before.netlist->nets.end(),
                                                     [&](const Net &net) { return net.id == id; })
                                      : std::vector<Net>::const_iterator{};
    if (!before.netlist || found == before.netlist->nets.end())
        return project_commands::unknown("net", id);
    if (auto refused = pin_refused(*before.netlist, pin))
        return *refused;
    auto netlist = *before.netlist;
    auto &net = netlist.nets[static_cast<std::size_t>(found - before.netlist->nets.begin())];
    net.pins.push_back(pin);
    return keep_netlist(Applied{before, shown_name(net)}, std::move(netlist));
}

Outcome connect_pins(const Model &before, const json::Value &args) {
    Applied result{before, ""};
    adopt_parts(result.model);
    auto netlist = netlist_to_change(result.model);
    const auto net = connect(result.model, netlist, text_of(args, "from"), text_of(args, "to"), text_of(args, "keep"));
    if (const auto *refused = std::get_if<Refusal>(&net))
        return *refused;
    result.name = shown_name(*net_with(netlist, std::get<std::string>(net)));
    return keep_netlist(std::move(result), std::move(netlist));
}

} // namespace

std::vector<Command> commands() {
    std::vector<Command> all{{"add_layout", &add_layout}, {"add_electronic_part", &add_electronic_part}, {"set_part_value", &set_part_value}, {"delete_electronic_part", &delete_electronic_part},
                             {"add_net", &add_net},       {"add_to_net", &add_to_net},                   {"connect_pins", &connect_pins}};
    for (const auto &some : {board_commands(), route_commands(), jumper_commands(), promote_commands(), breadboard_commands(), schematic_commands(), template_commands(), proto_commands(), wire_commands(), wiring_commands(), cable_commands(), pin_commands(), module_commands(), enclosure_commands(), cutout_commands(), case_commands(), linked_commands()})
        all.insert(all.end(), some.begin(), some.end());
    return all;
}

} // namespace core::electronics
