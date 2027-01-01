/**
 * @file
 * The job of a board of the project (R-ELEC-016, R-CAM-038): made with one command, and brought up to the board after a change.
 */
#pragma once

#include "core/cam/job.h"
#include "core/commands.h"
#include "core/electronics/layout.h"
#include "core/json.h"
#include "core/refusal.h"

#include <cstddef>
#include <functional>
#include <string>
#include <variant>

namespace core::cam {

/** What keeps a board from being milled (R-ELEC-016 C6). */
struct Hindrance {
    std::string problem = {};  ///< Why it cannot be checked at all.
    std::size_t errors = 0;    ///< Of the design check.
    std::size_t open = 0;      ///< Connections that no trace makes yet.
};
Hindrance hindrance_of(const Model &model, const electronics::Layout &layout, const std::function<bool()> &stop = {});

/** Why a job cannot be brought up to its board and has to be made anew: copper is on a side that no setup mills, or has gone from one. */
std::string anew_problem(const Model &model, const Job &job);

/** `command:mill_board` and `command:update_board_job` in the schema. */
std::variant<Applied, Refusal> mill_board(const Model &before, const json::Value &args);
std::variant<Applied, Refusal> update_board_job(const Model &before, const json::Value &args);

} // namespace core::cam
