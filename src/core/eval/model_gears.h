/**
 * @file
 * The step of a gear (R-MOT-004) and that of the holes for the motor that drives it (R-MOT-005), and what plan_of() takes from their
 * features. Only steps.cpp, which lists them in registry(), and the tests use this.
 */
#pragma once

#include "core/eval/steps.h"
#include "core/features/gear.h"

#include <string_view>

namespace eval::model_gears {

/** The type of the step that makes a gear, and of the one that cuts the holes for its motor into what carries both. */
inline constexpr const char *GEAR = "gear", *MOUNT = "gear_mount";

/** The backlash of gears that state none: the running clearance of the printer, as far as teeth of this size can give it (R-MOT-003 C2). */
double printed_backlash(const core::Model &model, double module);
/** The teeth that the settings of a gear describe. */
features::gear::Teeth teeth_of(const core::Model &model, const core::Feature &gear);

/**
 * A gear that lies on the xy plane about the z axis, with its first tooth on the x axis. The walls of its teeth are named by their
 * number, its ends and its bore by names that stay when the teeth change, so what is attached there stays too.
 */
kernel::Result<Solid> gear(const Inputs &inputs);
void read_gear(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Cuts the holes for a motor: its boss and its screws, each long enough to move the motor by `movement` to both sides. */
kernel::Result<Solid> mount(const Inputs &inputs);
void read_mount(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_gears
