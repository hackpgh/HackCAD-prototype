/**
 * @file
 * The common form of any board (R-ELEC-011 C1), whether it is drawn here, typed after one that somebody has, or comes from another
 * program: its outline, thickness and holes, and for each component where its body is, how high it is, its ports and whether it gets
 * warm. The 3D body of a board is made from this form alone. It has no traces, so drawing one leaves the body as it is.
 */
#pragma once

#include "core/electronics/board_shape.h"
#include "core/electronics/flat.h"
#include "core/electronics/layout.h"
#include "core/electronics/placed.h"
#include "core/features/extrude.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** How high the body of a component is whose height nobody knows (R-ELEC-011 C4). */
inline constexpr double UNKNOWN_HEIGHT = 1;

/** A hole through the board, with the name by which its wall is found again (C5). */
struct FormHole {
    std::string name; ///< `drill-2`, `via-1`, or `U1-pad-3` for the third pad of a part.
    Flat shape;
};

/** A component on the board. */
struct FormBody {
    std::string part;                     ///< Its designator.
    std::string name;                     ///< Of its library part.
    std::vector<kernel::Point2> outline;  ///< On the board.
    kernel::Point2 at;
    double rotation = 0;
    bool top = true;
    std::optional<double> height;         ///< Above the board; nothing when nobody knows it.
    std::vector<PlacedPort> ports;
    bool warm = false;
};

/** A board as everything that works with its form sees it. */
struct BoardForm {
    BoardShape shape;
    double thickness = BOARD_THICKNESS;
    std::vector<FormHole> holes;
    std::vector<FormBody> bodies;
};

/** The form of a milled board of the project. */
std::variant<BoardForm, Refusal> form_of(const Model &model, const Layout &layout);

/** The form of a board that somebody has, by its typed size and mounting holes. */
std::variant<BoardForm, Refusal> typed_form(double width, double height, double corner, double thickness, const std::vector<BoardHole> &holes);

/** The form without its components as text, for the step that makes the solid; and back. Nothing for what is no such text. */
std::string solid_text(const BoardForm &form);
std::optional<BoardForm> form_from(const std::string &text);

/**
 * The solid of the board: its lower face at z = 0, its middle at 0,0. Its faces are named after the pieces of the outline and the
 * holes, as `board-1/edge-2/side` and `board-1/drill-2/side`.
 */
kernel::Result<features::Named> solid_of(const BoardForm &form, std::string_view step);

/** What an outline with holes in it encloses on the plane at a height, with the names of its pieces, ready to extrude. */
features::Region region_of(std::string name, const Rim &outer, const std::vector<Rim> &holes, double z);

/** An outline with the names of its pieces, for the step that makes a solid from it; and back. */
json::Value rim_json(const Rim &rim);
std::optional<Rim> rim_from(const json::Value &value);

/** A plain body from a closed line of points, from z = 0 up. */
kernel::Result<features::Named> block_of(const std::vector<kernel::Point2> &outline, double height, std::string_view step);

} // namespace core::electronics
