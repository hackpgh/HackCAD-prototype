/**
 * @file
 * How two sides that are connected become one net in the circuit (R-ELEC-001 C6, C7): by `connect_pins`, and by a wire, a solder bridge
 * or a strip that is whole again (R-ELEC-006 C3), and how pins leave a net again (R-ELEC-006 C8, R-ELEC-031 C2); with what every command
 * that changes the circuit begins and ends with.
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/model.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {

/** One side of a new connection: its net, when it has one, and its pins that are on none. */
struct Side {
    std::string net; ///< The ID.
    std::vector<std::string> pins;
};

/** What a connection made of two sides. */
struct OneNet {
    std::string net;  ///< The ID of the net both are on; empty when one side holds nothing yet.
    std::string gone; ///< The ID of the net that went into it, if one did.
};

/** The number of a net's ID: the older of two nets has the lower one (R-ELEC-001 C6). */
unsigned long long age(const Net &net);

/** The net with an ID; null when there is none. */
const Net *net_with(const Netlist &netlist, const std::string &id);

/** A name that no net has yet: `SDA`, then `SDA 2`. */
std::string free_net_name(const Netlist &netlist, const std::string &wish);

/** The given names of the two nets when both have one, which may not become one net silently (R-ELEC-001 C7). */
std::optional<std::pair<std::string, std::string>> two_names(const Netlist &netlist, const Side &a, const Side &b);

/** Joins the sides in the netlist, with the number of a new net from `model`, which does not have the changed netlist yet; `keep` is the name to keep of two. */
std::variant<OneNet, Refusal> join_nets(Model &model, Netlist &netlist, const Side &a, const Side &b, const std::string &keep = {});

/** Connects two pins, on every layout too, and gives the ID of their net; refused with `net_name_conflict` when `keep` is needed (R-ELEC-001 C6, C7). */
std::variant<std::string, Refusal> connect(Model &model, Netlist &netlist, const std::string &from, const std::string &to, const std::string &keep = {});

/**
 * Takes pins off their net, and gives them one of their own when there are several; what stays keeps the net and its name. The layouts
 * forget a net that is gone, and wires whose ends are on two nets now go. `open` is a layout that the caller is changing, in place of the one of the model with its ID.
 */
std::optional<Refusal> take_off_net(Model &model, Netlist &netlist, const std::string &net, const std::vector<std::string> &pins, Layout *open = nullptr);

/** The project's netlist to change: a copy of the one it has, or a new empty one (R-ELEC-001 C1). */
Netlist netlist_to_change(Model &model);

/** Keeps a changed netlist; refuses it when it breaks a rule that check() knows, which a command must not let through. */
std::variant<Applied, Refusal> keep_netlist(Applied result, Netlist netlist);

} // namespace core::electronics
