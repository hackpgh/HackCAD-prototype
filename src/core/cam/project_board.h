/**
 * @file
 * A board that was drawn in the project as machining sees it (R-ELEC-016): its form and copper now, what tells one state of it from
 * another, and whether a job was made for the state it is in.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/milled_board.h"
#include "core/electronics/layout.h"
#include "core/model.h"

#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace core::cam {

/** The type of the step that makes the body of such a board. */
inline constexpr const char *PROJECT_BOARD = "board";

/** The layout that a body shows; null for every other body, and for one that is switched off. */
const electronics::Layout *layout_of_body(const Model &model, std::string_view body);
/** The body that shows a layout; empty when it has none. */
std::string body_of_layout(const Model &model, std::string_view layout);

/** The form and copper of a board of the project; refused as its outline is. */
std::variant<std::shared_ptr<const MilledBoard>, Refusal> milled_board_of(const Model &model, const electronics::Layout &layout);

/** The same with its place in the model, for board_copper(); nothing for a body that is no board of the project. */
std::optional<BoardCopper> project_copper(const Model &model, const std::string &body);

/**
 * What changes with everything that the milling goes by: copper and its nets, holes, outline, thickness, rules and bit (R-ELEC-016 C1).
 * Names, labels and the bodies of components are not in it. Empty for a body that is no board of the project.
 */
std::string board_revision(const Model &model, const std::string &body);

/** How a job stands to its board (R-ELEC-016 C8, R-CAM-038 C6). */
enum class BoardState {
    none,        ///< Its body is no board of the project.
    current,
    out_of_date, ///< The board was changed since.
    gone         ///< The board was deleted.
};
BoardState board_state(const Model &model, const Job &job);
/** What a member reads about it; empty while nothing is wrong. */
/** Why a board that is linked from a file cannot be milled: its copper stays in the file. Empty for a board that is drawn here. */
std::string linked_problem(const electronics::Layout &layout);

std::string board_state_text(BoardState state);

/** Something of a board that is not milled, and where it is on the board. */
struct LeftOut {
    std::string text;
    std::optional<cutting::Point> at = {};
};
/** Copper of a board of the project that nobody knows the place or the form of: parts without a footprint, traces of one point. */
std::vector<LeftOut> unknown_copper(const Model &model, const electronics::Layout &layout);
/** Holes, cut-outs, the outline and sides with copper that no operation of a job makes that is switched on. */
std::vector<LeftOut> not_made(const Model &model, const Job &job, const BoardCopper &source);

} // namespace core::cam
