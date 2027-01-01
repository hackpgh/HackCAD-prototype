/**
 * @file
 * Two sides of a connection made one net.
 */
#include "core/electronics/join_nets.h"

#include "core/electronics/boards.h"
#include "core/project_commands.h"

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

std::string free_net_name(const Netlist &netlist, const std::string &wish) {
    auto name = wish;
    for (int number = 2; std::ranges::find(netlist.nets, name, &Net::name) != netlist.nets.end(); ++number)
        name = wish + " " + std::to_string(number);
    return name;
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

std::variant<std::string, Refusal> connect(Model &model, Netlist &netlist, const std::string &from, const std::string &to, const std::string &keep) {
    for (const auto &pin : {from, to})
        if (!has_pin(netlist, pin))
            return Refusal{"`" + pin + "` is no pin of a part in the netlist."};
    if (from == to)
        return Refusal{"`args.from` and `args.to` are the same pin: " + from};
    const auto *a = net_of(netlist, from);
    const auto *b = net_of(netlist, to);
    if (a && a == b)
        return Refusal{from + " and " + to + " are on the net " + shown_name(*a) + " already."};
    const auto side = [](const Net *net, const std::string &pin) { return net ? Side{.net = net->id, .pins = {}} : Side{.net = {}, .pins = {pin}}; };
    const auto one = side(a, from), other = side(b, to);
    if (const auto names = two_names(netlist, one, other); names && keep != names->first && keep != names->second)
        return Refusal{"net_name_conflict: connecting " + from + " to " + to + " would join the nets " + names->first + " and " + names->second +
                       "; say which name to keep."};
    const auto joined = join_nets(model, netlist, one, other, keep);
    if (const auto *refused = std::get_if<Refusal>(&joined))
        return *refused;
    const auto &[net, gone] = std::get<OneNet>(joined);
    if (!gone.empty())
        merge_copper(model, gone, net);
    return net;
}

std::optional<Refusal> take_off_net(Model &model, Netlist &netlist, const std::string &id, const std::vector<std::string> &pins, Layout *open) {
    const auto net = std::ranges::find(netlist.nets, id, &Net::id);
    if (net == netlist.nets.end())
        return std::nullopt;
    std::vector<std::string> leaving;
    std::erase_if(net->pins, [&](const std::string &pin) {
        const bool leaves = std::ranges::find(pins, pin) != pins.end();
        if (leaves)
            leaving.push_back(pin);
        return leaves;
    });
    const auto railed = [&](const Layout &one) { return std::ranges::any_of(one.rails, [&](const auto &rail) { return rail.second == id; }); };
    const bool on_rail = std::ranges::any_of(model.layouts, [&](const auto &one) { return railed(open && open->id == one->id ? *open : *one); });
    if (net->name.empty() && (net->pins.empty() || (net->pins.size() == 1 && !on_rail)))
        netlist.nets.erase(net);
    if (leaving.size() > 1) {
        if (netlist.nets.size() >= MOST_NETS)
            return Refusal{"A netlist has " + std::to_string(MOST_NETS) + " nets at most."};
        netlist.nets.push_back({.id = "net-" + project_commands::next_number(model, "net"), .name = "", .role = "signal", .pins = std::move(leaving), .unknown = {}});
    }
    std::erase_if(netlist.wires, [&](const LooseWire &wire) {
        const auto *from = net_of(netlist, wire.from);
        return !from || from != net_of(netlist, wire.to);
    });
    for (auto &one : model.layouts)
        if (auto changed = *one; loosen_nets(changed, netlist))
            one = std::make_shared<const Layout>(std::move(changed));
    if (open)
        loosen_nets(*open, netlist);
    return std::nullopt;
}

Netlist netlist_to_change(Model &model) {
    if (model.netlist)
        return *model.netlist;
    return Netlist{.id = "netlist-" + project_commands::next_number(model, "netlist"), .parts = {}, .nets = {}, .unknown = {}};
}

std::variant<Applied, Refusal> keep_netlist(Applied result, Netlist netlist) {
    if (auto refused = check(netlist))
        return *refused;
    result.model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return result;
}

} // namespace core::electronics
