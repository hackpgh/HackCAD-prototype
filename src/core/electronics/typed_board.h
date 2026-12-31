/**
 * @file
 * A board that somebody has, typed from measurements (R-ELEC-025): its size, its mounting holes, its ports and how far its parts
 * reach above and below it. It is the feature `reference_board`, whose settings are `length`, `width`, `thickness`, `above`, `below`,
 * `hole` (a diameter) with `across` and `along` (the spacing of four holes around the middle), or `holes` with a place for each, and
 * `ports`. Places are measured from the lower left corner of the board; the solid has its middle at 0,0 and its lower face at z = 0.
 */
#pragma once

#include "core/electronics/board_form.h"
#include "core/json.h"
#include "core/library/electronic.h"
#include "core/model.h"
#include "core/refusal.h"

#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** The type of its step. */
inline constexpr const char *REFERENCE_BOARD = "reference_board";

/** The board in its own frame. */
struct TypedBoard {
    double length = 0, width = 0, thickness = 0;
    double above = 0, below = 0;     ///< How far the tallest part reaches beyond either face.
    std::vector<library::Bore> holes;
    std::vector<library::Port> ports; ///< `up` is the middle of the opening above the lower face.

    std::vector<kernel::Point2> outline() const;
};

/** The board that the settings describe; refused with the hole or port that does not fit named. */
std::variant<TypedBoard, Refusal> typed_board(const json::Object &params, Units units);

/** The board in the common form of any board (C1). */
std::variant<BoardForm, Refusal> form_of(const TypedBoard &board, const std::string &name);

} // namespace core::electronics
