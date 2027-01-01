#include "core/electronics/rail_nets.h"

#include "core/electronics/boards.h"
#include "core/electronics/holes.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/wiring.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

/** What a conductor of the board holds. */
struct Conductor {
    std::vector<std::string> pins;
    std::set<std::string, std::less<>> rails, rail_nets;
};

std::vector<Conductor> conductors(const Wiring &wiring) {
    std::vector<Conductor> result(wiring.island.size());
    for (const auto &one : wiring.terminals) {
        auto &conductor = result[wiring.island[one.group]];
        if (!one.pin.empty())
            conductor.pins.push_back(one.pin);
        else if (!one.net.empty())
            conductor.rail_nets.insert(one.net);
        if (auto rail = rail_of(one.hole); !rail.empty())
            conductor.rails.insert(std::move(rail));
    }
    for (std::size_t run = 0; run < wiring.bare.joined.size(); ++run) // a rail that only wires reach has no terminal
        for (const auto &one : wiring.bare.joined[run].runs)
            if (!one.rail.empty())
                result[wiring.island[run]].rails.insert(one.rail);
    return result;
}

/** The voltage that a supply pin has in its name, as `5V` or `3V3`; nothing for `VIN`. */
std::optional<std::string> voltage_of(const Pin &pin) {
    static const std::regex whole("([0-9]+)[Vv]([0-9]*)"), point("([0-9]+)[.]([0-9]+)[Vv]");
    std::smatch found;
    const auto &name = pin.name.empty() ? pin.number : pin.name;
    if (!std::regex_match(name, found, whole) && !std::regex_match(name, found, point))
        return std::nullopt;
    return found[1].str() + "V" + found[2].str();
}

struct Called {
    std::string name, role;
};

/** What the pins on a rail call its net (C3); nothing when they do not say it. */
std::optional<Called> called(const Netlist &netlist, const std::vector<std::string> &pins) {
    std::set<std::optional<std::string>> voltages;
    for (const auto &pin : pins) {
        const auto *part = part_named(netlist, designator_of(pin));
        const auto found = std::ranges::find(part->pins, number_of_pin(pin), &Pin::number);
        if (found->role == "ground")
            return Called{"GND", "ground"};
        if (found->role == "supply")
            voltages.insert(voltage_of(*found));
    }
    return voltages.size() == 1 && *voltages.begin() ? std::optional(Called{**voltages.begin(), "supply"}) : std::nullopt;
}

/** Makes one net of a conductor and gives its ID; empty when it holds no net and at most one pin. */
std::variant<std::string, Refusal> one_net(Model &model, Netlist &netlist, const Conductor &conductor, std::map<std::string, std::string> &now) {
    std::optional<Side> whole;
    const auto take = [&](const Side &side) -> std::optional<Refusal> {
        if (!whole) {
            whole = side;
            return std::nullopt;
        }
        if (const auto names = two_names(netlist, *whole, side))
            return Refusal{"net_name_conflict: The board joins the nets " + names->first + " and " + names->second +
                           ". Take the connection off the board, or join the nets in the circuit, and promote again."};
        const auto joined = join_nets(model, netlist, *whole, side);
        if (const auto *refused = std::get_if<Refusal>(&joined))
            return *refused;
        const auto &[net, gone] = std::get<OneNet>(joined);
        if (!gone.empty()) {
            merge_copper(model, gone, net);
            now[gone] = net;
        }
        whole = Side{.net = net, .pins = {}};
        return std::nullopt;
    };
    for (auto net : conductor.rail_nets) {
        for (auto merged = now.find(net); merged != now.end(); merged = now.find(net))
            net = merged->second;
        if (auto refused = take({.net = net, .pins = {}}))
            return *refused;
    }
    for (const auto &pin : conductor.pins) {
        const auto *net = net_of(netlist, pin);
        if (auto refused = take(net ? Side{.net = net->id, .pins = {}} : Side{.net = {}, .pins = {pin}}))
            return *refused;
    }
    return whole ? whole->net : std::string();
}

/** Gives the net of a rail its name (C3). */
std::optional<Refusal> name_rail(Model &model, Netlist &netlist, const Conductor &conductor, std::string id, const RailNames &typed, std::vector<NamelessRail> &nameless) {
    const auto *net = net_with(netlist, id);
    if (net && !net->name.empty())
        return std::nullopt;
    auto name = called(netlist, conductor.pins);
    if (!name && !net)
        return std::nullopt; // one lead alone in a rail connects nothing
    for (const auto &rail : conductor.rails)
        if (const auto given = typed.find(rail); !name && given != typed.end()) {
            if (std::ranges::find(netlist.nets, given->second, &Net::name) != netlist.nets.end())
                return Refusal{"name_taken: The circuit has a net " + given->second + " already. Type another name for the rail " + rail + "."};
            name = Called{given->second, "supply"};
        }
    if (!name) {
        nameless.push_back({*conductor.rails.begin(), conductor.pins});
        return std::nullopt;
    }
    if (!net) {
        if (netlist.nets.size() >= MOST_NETS)
            return Refusal{"A netlist has " + std::to_string(MOST_NETS) + " nets at most."};
        id = "net-" + project_commands::next_number(model, "net");
        netlist.nets.push_back({.id = id, .name = "", .role = "", .pins = conductor.pins, .unknown = {}});
    }
    auto &named = *std::ranges::find(netlist.nets, id, &Net::id);
    named.name = free_net_name(netlist, name->name);
    named.role = name->role;
    return std::nullopt;
}

} // namespace

std::optional<Refusal> take_connections(Model &model, Netlist &netlist, const Layout &layout, const RailNames &typed, std::vector<NamelessRail> &nameless) {
    std::map<std::string, std::string> now; // the net that each one went into
    for (const auto &conductor : conductors(wiring_of(&netlist, layout))) {
        if (conductor.pins.empty())
            continue;
        const auto net = one_net(model, netlist, conductor, now);
        if (const auto *refused = std::get_if<Refusal>(&net))
            return *refused;
        if (conductor.rails.empty())
            continue;
        if (auto refused = name_rail(model, netlist, conductor, std::get<std::string>(net), typed, nameless))
            return refused;
    }
    return std::nullopt;
}

} // namespace core::electronics
