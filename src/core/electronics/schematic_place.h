/**
 * @file
 * Where the parts of a schematic go: near those they are connected to, ground down and supply up. A part finds its place among the
 * parts before it in the netlist and moves none of them (R-ELEC-015 C6).
 */
#pragma once

#include "core/electronics/schematic.h"
#include "core/electronics/schematic_symbols.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace core::electronics::schematic {

/** A pin, by the place of its part in the netlist and its own in the part. */
struct PinPlace {
    std::size_t part = 0, pin = 0;
};

/** What the places follow from. */
struct Wanted {
    std::vector<std::vector<Shape>> shapes;         ///< By part, the ways to draw it.
    std::vector<std::vector<std::string>> roles;    ///< By part and pin, the role of its net; empty for a pin on none.
    std::vector<std::vector<std::size_t>> net;      ///< By part and pin, its place in `pins`; NO_NET for a pin that draws no part near.
    std::vector<std::vector<PinPlace>> pins;        ///< By net.
};
inline constexpr std::size_t NO_NET = static_cast<std::size_t>(-1);

/** The first point outside the area of a part on the way straight out of a pin. */
At exit_of(const Box &area, const DrawnPin &pin);

/** For each part one of its shapes at its place; fewer when `stop` ended it. */
std::vector<Shape> place(const Wanted &wanted, const std::function<bool()> &stop);

} // namespace core::electronics::schematic
