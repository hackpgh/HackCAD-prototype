/**
 * @file
 * The motor of a printed gear (R-MOT-005): it stands on the axis of the gear, fastened to what carries the gear, with its shaft through
 * it. There is no record of its own for this: the motor of a gear is the part that is fastened there and states a shaft.
 */
#pragma once

#include "core/assembly/gear_pairs.h"
#include "core/commands.h"
#include "core/features/gear.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

/** How far a motor can move to each side in its holes when nobody says, in mm (R-MOT-005 C3). */
inline constexpr double MOTOR_MOVEMENT = 1.5;

/** A motor that drives a gear of a pair, and where it stands from that gear. */
struct GearMotor {
    bool on_pinion = true;
    std::string mate;   ///< It holds the motor.
    double height = 0;  ///< Of its seat from the origin of the gear, along the axis of the gear.
    double way = -1;    ///< -1 when it points away from the gear, below what carries it.
    double slot = 0;    ///< The direction of its long holes in its own axes, in degrees.
};
/** The motors of both gears of a pair; mostly one. */
std::vector<GearMotor> motors_of(const core::Model &model, const GearPair &pair);

/** Sets a motor to its gear, which stands elsewhere now, and its long holes in line with both gears again (C6). */
void bring_motor(core::Model &model, const GearPair &pair, const GearMotor &motor);

/** What a number of a feature is; 0 when it has none. */
double number_in(const core::Feature &feature, std::string_view name);
/** Why a gear has no room for a shaft: no wall that the printer can lay would be left inside its teeth. */
std::optional<std::string> too_thin(const core::Model &model, const features::gear::Teeth &teeth, double shaft);

/** The command `drive_gear`. */
std::variant<core::Applied, core::Refusal> drive_gear(const core::Model &before, const json::Value &args);

} // namespace assembly
