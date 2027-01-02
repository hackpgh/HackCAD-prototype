/**
 * @file
 * The lines of a schematic. Two nets never share a piece of a line, nor a bend, an end or a join: lines of two nets meet only where
 * both go straight through, at right angles, and three ends of one net meet in a dot, never four (IEEE Std 315-1975, p. 40 and 41).
 */
#pragma once

#include "core/electronics/schematic.h"
#include "core/electronics/schematic_place.h"
#include "core/electronics/schematic_symbols.h"

#include <functional>
#include <optional>
#include <vector>

namespace core::electronics::schematic {

/** A net as lines. */
struct Route {
    std::vector<Stroke> lines;
    std::vector<At> dots;
    int longest = 0; ///< From one of its pins to another along the lines.
};

/** How often the line of one net crosses others, for the nets that have lines; 0 for the others. */
std::vector<std::vector<int>> crossings_of(const std::vector<std::optional<Route>> &routes);

/** By net of `lines`: its lines, or nothing for one that would go too far or finds no way. */
std::vector<std::optional<Route>> route(const std::vector<Shape> &parts, const std::vector<std::vector<PinPlace>> &lines, const std::function<bool()> &stop);

} // namespace core::electronics::schematic
