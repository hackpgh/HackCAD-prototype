/**
 * @file
 * Two sides of a connection made one net.
 */
#include "core/electronics/join_nets.h"

#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

Net &net_to_change(Netlist &netlist, const std::string &id) { return *std::ranges::find(netlist.nets, id, &Net::id); }

void put_on(Net &net, const Side &side) { net.pins.insert(net.pins.end(), side.pins.begin(), side.pins.end()); }

/** Joins the net `young` into `old`: the older ID and place, the given name and its role, all pins (C6). */
void merge(Net &old, const Net &young, const std::string &keep) {
    if (keep.empty() ? old.name.empty() && !young.name.empty() : young.name == keep) {
        old.name = young.name;
        old.role = young.role;
    }
    old.pins.insert(old.pins.end(), young.pins.begin(), young.pins.end());
}

} // namespace

unsigned long long age(const Net &net) {
    const auto dash = net.id.rfind('-');
    const auto digits = dash == std::string::npos ? std::string() : net.id.substr(dash + 1);
    return !digits.empty() && digits.size() < 19 && std::ranges::all_of(digits, [](char c) { return c >= '0' && c <= '9'; }) ? std::stoull(digits) : 0;
}

const Net *net_with(const Netlist &netlist, const std::string &id) {
    const auto found = std::ranges::find(netlist.nets, id, &Net::id);
    return found == netlist.nets.end() ? nullptr : &*found;
}

std::optional<std::pair<std::string, std::string>> two_names(const Netlist &netlist, const Side &a, const Side &b) {
    const auto *one = net_with(netlist, a.net), *other = net_with(netlist, b.net);
    if (!one || !other || one == other || one->name.empty() || other->name.empty())
        return std::nullopt;
    return std::pair(one->name, other->name);
}

std::variant<OneNet, Refusal> join_nets(Model &model, Netlist &netlist, const Side &a, const Side &b, const std::string &keep) {
    const auto *one = net_with(netlist, a.net), *other = net_with(netlist, b.net);
    if ((!one && a.pins.empty()) || (!other && b.pins.empty()))
        return OneNet{.net = one ? one->id : other ? other->id : std::string(), .gone = {}};
    OneNet result;
    if (!one && !other) {
        if (netlist.nets.size() >= MOST_NETS)
            return Refusal{"A netlist has " + std::to_string(MOST_NETS) + " nets at most."};
        result.net = "net-" + project_commands::next_number(model, "net");
        netlist.nets.push_back({.id = result.net, .name = "", .role = "signal", .pins = {}, .unknown = {}});
    } else if (!one || !other || one == other) {
        result.net = one ? one->id : other->id;
    } else {
        const bool in_order = age(*one) <= age(*other);
        const auto &old = in_order ? *one : *other;
        const auto young = in_order ? *other : *one; // a copy, as it is taken out
        result = {.net = old.id, .gone = young.id};
        merge(net_to_change(netlist, old.id), young, two_names(netlist, a, b) ? keep : std::string());
        std::erase_if(netlist.nets, [&](const Net &net) { return net.id == young.id; });
    }
    auto &net = net_to_change(netlist, result.net);
    put_on(net, a);
    put_on(net, b);
    return result;
}

} // namespace core::electronics
