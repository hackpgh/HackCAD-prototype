/**
 * @file
 * The outline of a milled board (R-ELEC-008 C2): a rectangle with rounded corners, or the one closed profile of a sketch, whose
 * holes are cut-outs. In mm from its middle.
 */
#pragma once

#include "core/electronics/layout.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** A closed line, with a name for each piece of it, by which the side it becomes is found again (R-ELEC-011 C5). */
struct Rim {
    kernel::Outline line;
    std::vector<std::string> names;
    std::vector<kernel::Point2> corners = {}; ///< The same as points, for measuring and drawing.
};

/** The form of a board without its holes. */
struct BoardShape {
    Rim outer;
    std::vector<Rim> cut_outs;
    double width = 0, height = 0; ///< Of the upright rectangle round it.
};

/** A closed line with the points for measuring it, close enough for a corner of 25 mm to be off by less than 0.002 mm. */
Rim rim_of(kernel::Outline line, std::vector<std::string> names);

/** A closed line as `{line, names}`, and back; nothing for what is none. */
json::Value rim_json(const Rim &rim);
std::optional<Rim> rim_from(const json::Value &value);

/** The area of the board, without its cut-outs, in mm². */
double area_of(const BoardShape &shape);

/** A rectangle; refused with `outline_not_valid` when the corner is not from 0 to half the shorter side. */
std::variant<BoardShape, Refusal> rectangle(double width, double height, double corner);

/** The one closed profile of a sketch, its middle at 0,0; refused with `outline_not_valid` when it has none, or more than one. */
std::variant<BoardShape, Refusal> shape_of_sketch(const Feature &sketch);

/** The form of a milled board now. */
std::variant<BoardShape, Refusal> shape_of(const Model &model, const Layout &layout);

} // namespace core::electronics
