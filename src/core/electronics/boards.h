/**
 * @file
 * The milled boards of a project among its parts and features (R-ELEC-011 C2): the part "Board" has a feature `board`, which makes the
 * solid, and a feature `board_component` for each part on it. The commands are in board_commands.cpp.
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** The layout with an ID; null when there is none. */
const Layout *layout_named(const Model &model, std::string_view id);

/** Fills in a new milled board from the arguments of `add_layout`, and gives the project the part that is its body. */
std::optional<Refusal> begin_board(Model &model, Layout &layout, const json::Value &args);

/**
 * After parts or features were deleted: a board whose body is gone goes with its layout, and a part whose body is gone comes off its
 * board. A layout that had no body before, as one of an older file, stays.
 */
void follow_deleted(const Model &before, Model &model);

/** Takes the bodies of an electronic part off the boards, and all copper of nets that are not in the netlist any longer. */
void forget_part(Model &model, const Netlist &netlist, const std::string &designator);

/** Gives the copper of one net to another, which it was merged into. */
void merge_copper(Model &model, const std::string &from, const std::string &into);

/** The commands `place_on_board` and `change_trace`, which the previews try on a copy of the model. */
std::variant<Applied, Refusal> place_on_board(const Model &before, const json::Value &args);
std::variant<Applied, Refusal> change_trace(const Model &before, const json::Value &args);

/** The commands of a milled board. */
std::vector<Command> board_commands();

/** The views `board`, `board_check`, `trace_preview` and `spot_preview`. */
std::vector<NamedView> board_views();
/** Those that can be read apart. */
std::vector<ApartView> board_apart_views();

} // namespace core::electronics
