/**
 * @file
 * The step of holes (R-FEAT-016, R-FEAT-017), and what plan_of() takes from its feature. Only steps.cpp, which lists it in
 * registry(), and the tests use this.
 *
 * A hole step works on the body of the face it starts on. Its picks are that face, then the round edge of each position
 * that is centred on one. Step::references has `kind`, `size`, `through` (`yes`), `thread` (`modelled`), `hand` (`left`)
 * and `positions`: as the feature has them, with an edge replaced by the number of its pick. Step::values has the sizes,
 * from the library unless the size is `custom`, and the printer's `clear`.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_holes {

/** Holes of one type and size at one or more positions on a face, cut into its body in one step. */
kernel::Result<Solid> hole(const Inputs &inputs);

/** Takes the type, the size and its numbers, the face, the positions and the printer's clearance of a hole step. */
void read_hole(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_holes
