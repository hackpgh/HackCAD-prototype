#pragma once

/**
 * @file
 * The commands for belts between pulleys (R-MOT-006): `add_belt_drive` and `edit_belt_drive`, and the same work as a trial for the
 * panel.
 */

#include "core/assembly/mate_commands.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include <string>
#include <variant>
#include <vector>

namespace assembly {

/** What a command would make: the link is in `made`. */
struct BeltPlan {
    std::string link;
    core::Applied made;
};
/** Takes the name of one of the two commands and its arguments. */
std::variant<BeltPlan, Clash> plan_belt(const core::Model &model, const std::string &type, const json::Value &args);

/** How far the idler, the last wheel, has to go away from the motor for the closed loop that was chosen; nothing without one. */
std::optional<double> idler_move(const core::Model &model, const MotionLink &link);
/** `2.0 mm away from the motor` */
std::string move_words(double move);

std::vector<core::Command> belt_commands();

} // namespace assembly
