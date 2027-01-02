/**
 * @file
 * What a project keeps of its schematic (M-ELEC-2, R-ELEC-046 C4 to C6): the style of the symbols and the places that a member gave them.
 * No connection is in it. In the document it is the member `schematic`: `style`, `ansi` or `iec`, and `places`, by designator `at`, two
 * numbers in steps of 2.54 mm, and `turn` in quarters clockwise. The places of parts that are gone stay until a symbol is moved.
 */
#pragma once

#include "core/electronics/schematic.h"
#include "core/json.h"

#include <optional>

namespace core::electronics {

struct KeptSchematic {
    bool iec = false;            ///< American symbols to start with.
    schematic::Places places = {}; ///< Empty until a member moved a symbol: HackCAD places them all.
    json::Object unknown = {};
};

/** A place of two numbers in steps; nothing when there are not two, which the schema does not check. */
std::optional<schematic::At> symbol_place(const json::Value &value);

/** Reads it from a value that the schema found to be right. */
KeptSchematic kept_schematic_of(const json::Value &value);
json::Value to_json(const KeptSchematic &kept);

} // namespace core::electronics
