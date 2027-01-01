/**
 * @file
 * A board that is milled from copper-clad stock: its form with its holes, and the copper on both of its sides (R-CAM-035 C1). All of
 * machining asks board_copper() for it and for nothing else, so that boards from other places need only be added there.
 */
#pragma once

#include "core/cam/copper.h"
#include "core/cam/workpiece.h"
#include "core/electronics/board_form.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** The type of the step that makes a board from imported layers. */
inline constexpr const char *MILLED_BOARD = "milled_board";

/** How thick the copper is when nobody says it, in mm: 1 oz per square foot. */
inline constexpr double COPPER_THICKNESS = 0.035;

/** A board with its middle at 0,0 and its underside at 0, everything seen from above. */
struct MilledBoard {
    electronics::BoardForm form;
    Copper top = {}, bottom = {};
    double copper = COPPER_THICKNESS;
};
/** As the step keeps it, and back; nothing for what is no such text. The member `form` is what the solid is made from. */
std::string text_of(const MilledBoard &board);
std::shared_ptr<const MilledBoard> milled_board_from(const std::string &text);

/** The board that a body is, and where it lies in the model. */
struct BoardCopper {
    std::shared_ptr<const MilledBoard> board;
    kernel::Motion at;
    std::string problem = {}; ///< Why its copper does not lie where the board shows it.
};
/** Nothing for a body that is no board. */
std::optional<BoardCopper> board_copper(const Model &model, const std::string &body);

/** One side of a board as the bit sees it, in the coordinates of a setup, or in `problem` why it cannot be told. */
struct CopperSide {
    Copper copper = {}, below = {};    ///< On the side that looks up, and on the other.
    bool top = true;                   ///< Whether the upper side of the board looks up.
    std::string problem = {};
};
CopperSide copper_side(const BoardCopper &source, const Workpiece &piece);

/** Where copper is nearest to the edge of the board, on the board. */
struct EdgeGap {
    cutting::Point at;
    double width = 0; ///< 0 where the copper reaches the edge.
    bool top = true;
};
/** All shapes nearer to an edge than `least`, each once, the nearest first. */
std::vector<EdgeGap> near_edge(const MilledBoard &board, double least);

} // namespace core::cam
