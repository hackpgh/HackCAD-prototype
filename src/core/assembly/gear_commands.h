/**
 * @file
 * Makes and changes pairs of printed gears (R-MOT-003, R-MOT-004): the two parts, their joints on a face or on two shafts, and the link
 * that turns them together, each time as one step of Undo. The same work as a trial is what the panel shows before.
 */
#pragma once

#include "core/assembly/mates.h"
#include "core/commands.h"
#include "core/features/gear_teeth.h"
#include "core/json.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace assembly {

/** How wide the gears are that nobody gave a width, in mm, and how far above a face they stand so that they do not rub on it. */
inline constexpr double GEAR_WIDTH = 8, GEAR_LIFT = 0.5;

/** What `add_gear_pair` or `edit_gear_pair` would do. */
struct GearPlan {
    features::gear::Choice choice;   ///< With offers when nothing fits.
    double backlash = 0;
    bool printed = true;             ///< The backlash follows the printer.
    std::optional<double> distance;  ///< Of shafts that are there already.
    std::string link;                ///< Its ID in `made`.
    core::Applied made;              ///< Only with choice.pair.
};
/** A clash for arguments that say nothing useful, such as a face that is not flat. */
std::variant<GearPlan, Clash> plan_gears(const core::Model &model, const std::string &type, const json::Value &args);

/** The teeth that `add_gear_pair` would take, while nobody said where the gears stand; its `made` has no pair. */
std::variant<GearPlan, Clash> plan_teeth(const core::Model &model, const json::Value &args);

std::vector<core::Command> gear_commands();

} // namespace assembly
