/**
 * @file
 * How two sides that are connected become one net in the circuit (R-ELEC-001 C6, C7): by `connect_pins`, and by a wire, a solder bridge
 * or a strip that is whole again (R-ELEC-006 C3).
 */
#pragma once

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

/** The given names of the two nets when both have one, which may not become one net silently (R-ELEC-001 C7). */
std::optional<std::pair<std::string, std::string>> two_names(const Netlist &netlist, const Side &a, const Side &b);

/** Joins the sides in the netlist, with the number of a new net from `model`, which does not have the changed netlist yet; `keep` is the name to keep of two. */
std::variant<OneNet, Refusal> join_nets(Model &model, Netlist &netlist, const Side &a, const Side &b, const std::string &keep = {});

} // namespace core::electronics
