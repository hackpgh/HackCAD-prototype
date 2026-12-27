/**
 * @file
 * The step of a joint of woodworking (R-WOOD-005, R-WOOD-006), and what plan_of() takes from its feature. Only steps.cpp,
 * which lists it in registry(), core/joints and the tests use this.
 *
 * A joint stands on two bodies, as a snap fit does: the first gets the groove or the mortise, the second goes in. Each half
 * lays the joint out from both bodies as they were before it (features::joint::layout()), so neither waits for the other.
 * The two may be in different parts. Pocket holes add a third body, the screws, which is bought.
 *
 * The faces are called `joint-1/(groove)/bottom`, `…/cheek1`, `…/cheek2`, `…/edge1`, `…/edge2`, with `rabbet`, `slot1`,
 * `finger1`, `mortise`, `tenon`, `hole1`, `pocket1`, `pilot1`, `screw1` and `head1` for the other pieces.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/features/joint.h"
#include "core/kernel/kernel.h"

#include <optional>
#include <string>
#include <string_view>

namespace eval::model_joints {

/** One half of a joint, or its screws; references["side"] is `first`, `second` or `screws`. */
kernel::Result<Solid> joint(const Inputs &inputs);
/** Takes the two bodies, each as its last step before the joint left it, and the kind. */
void read_joint(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
/** One half onto each body, in whichever part it is, and the screws as a body of their own. */
void place_joint(Plan &plan, Step step, std::string_view part);

/** The settings of the step of a joint. */
features::joint::Settings settings_of(const Step &step);

/** The last step of a body that is on, as Step::after names it; empty when there is none. */
std::string last_step(const Body &body);

} // namespace eval::model_joints
