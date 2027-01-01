/**
 * @file
 * A proto board made into a board of its own, milled or perfboard, over the same circuit (R-ELEC-017): worked out once, for the command
 * `promote_board` and for the view `promote_plan` that the dialog shows before.
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/rail_nets.h"
#include "core/electronics/rules.h"
#include "core/json.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {

/** What a promotion comes to. */
struct Promotion {
    std::string problem; ///< Why it is refused; empty when it is not.
    Applied result;      ///< With the new board as the last layout, when it is not.
    std::vector<NamelessRail> nameless;
    std::vector<std::string> beside; ///< Parts that were not on the board and are put beside the others (C7).
    std::vector<std::string> off;    ///< Parts that have no place on a board, as a motor.
    std::size_t unwired = 0;         ///< Connections that the board did not have yet; the new one has them as open ones.
    std::optional<std::pair<double, double>> least; ///< The smallest board that holds the parts, in mm, or in columns and rows of a perfboard (C8).
    std::optional<std::pair<double, double>> size;  ///< Of the new board, in the same way.
    std::optional<Rules> rules;                     ///< Of a milled one.
};

Promotion promote(const Model &before, const json::Value &args);

} // namespace core::electronics
