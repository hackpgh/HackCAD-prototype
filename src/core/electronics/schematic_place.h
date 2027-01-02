/**
 * @file
 * Where the parts of a schematic go: first those that a member put somewhere, then the controller, then the others in their order, near
 * those they are connected to, on their side of the controller, ground down and supply up (R-ELEC-046 C1). A part finds its place among
 * those before it and moves none of them (R-ELEC-015 C6).
 */
#pragma once

#include "core/electronics/schematic.h"
#include "core/electronics/schematic_symbols.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics::schematic {

/** A pin, by the place of its part in the netlist and its own in the part. */
struct PinPlace {
    std::size_t part = 0, pin = 0;
};

inline constexpr std::size_t NO_NET = static_cast<std::size_t>(-1), NO_PART = static_cast<std::size_t>(-1);

/** What the places follow from. */
struct Wanted {
    std::vector<std::vector<Shape>> shapes;         ///< By part, the ways to draw it.
    std::vector<std::vector<std::string>> roles;    ///< By part and pin, the role of its net; empty for a pin on none.
    std::vector<std::vector<std::size_t>> net;      ///< By part and pin, its place in `pins`; NO_NET for a pin that draws no part near.
    std::vector<std::vector<PinPlace>> pins;        ///< By net.
    std::vector<int> side;                          ///< By part: -1 for left of the controller, 1 for right of it, 0 for anywhere.
    std::size_t controller = NO_PART;
    std::vector<std::optional<Kept>> kept;          ///< By part: where a member put it.
    std::vector<std::size_t> order;                 ///< In which the others find their places.
};

/** The first point outside the area of a part on the way straight out of a pin. */
At exit_of(const Box &area, const DrawnPin &pin);

/** For each part one of its shapes at its place; none when `stop` ended it. */
std::vector<Shape> place(const Wanted &wanted, const std::function<bool()> &stop);

} // namespace core::electronics::schematic
