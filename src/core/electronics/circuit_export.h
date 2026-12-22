/**
 * @file
 * The circuit as one JSON file for HackBench (R-ELEC-002, A-XCH-1): `format` "hackcad-circuit", `version` 1, the parts with their
 * ratings, the nets with their pins as "U1.D9", and the proto-board layouts. A milled board is left out: HackBench builds on proto
 * boards. Keys come in the order of their names and lists in the order of the netlist, so an unchanged circuit gives the same bytes.
 */
#pragma once

#include "core/model.h"
#include "core/refusal.h"

#include <string>
#include <variant>

namespace core::electronics {

/** The version of the circuit file this HackCAD writes. */
inline constexpr int CIRCUIT_VERSION = 1;

/** The bytes of the circuit file, or `nothing_to_export` when the netlist has no parts (R-ELEC-002 C6). */
std::variant<std::string, Refusal> circuit_file(const Model &model);

} // namespace core::electronics
