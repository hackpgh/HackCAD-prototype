/**
 * @file
 * What the views of milled and proto boards write alike: a part with its pads and outline, the parts that are not on the board yet,
 * and the nets with the names people see.
 */
#pragma once

#include "core/electronics/layout.h"
#include "core/electronics/placed.h"
#include "core/json.h"
#include "core/model.h"

#include <optional>
#include <string>

namespace core::electronics {

/** A number, or null for nothing. */
json::Value optional_json(const std::optional<double> &value);

/** What the member reads for a net; empty for none. */
std::string shown(const Model &model, const std::string &net);

/** A part where it lies. */
json::Value part_json(const Model &model, const PlacedPart &part);
/** The same for a part of a board from KiCad, whose nets are given by their names. */
json::Value part_json(const PlacedPart &part, const std::string &value);

/** The parts of the circuit that are not on the board, with their names from the library. */
json::Value unplaced_json(const Model &model, const Layout &layout);

/** The widths and clearances of a board. */
json::Value rules_json(const Board &board);

/** All nets of the circuit. */
json::Value nets_json(const Model &model);

} // namespace core::electronics
