/**
 * @file
 * A wire between two pins that no board makes, put into the circuit (R-ELEC-031 C2): by hand, by a preset, by the pin map, or by a
 * pasted list.
 */
#pragma once

#include "core/model.h"
#include "core/refusal.h"

#include <string>
#include <variant>

namespace core::electronics {

/** When the netlist keeps a wire as drawn: whenever no board makes it, or only when a pin has no place, so that the list finds the shortest wires itself. */
enum class Draw { always, without_place };

/**
 * Connects two pins of the model's circuit and keeps the wire, unless both parts are on one board, which then has to make the
 * connection: true. Refused when that wire is there already, or as connect() refuses. The model is spent when it is refused.
 */
std::variant<bool, Refusal> add_wire_between(Model &model, const std::string &from, const std::string &to, const std::string &keep = {},
                                             Draw draw = Draw::always);

} // namespace core::electronics
