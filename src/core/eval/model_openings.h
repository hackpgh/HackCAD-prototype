/**
 * @file
 * The step of a diffuser (R-FEAT-033), and what plan_of() takes from its feature. Only steps.cpp, which puts it in the
 * registry, uses this file.
 *
 * A diffuser is a body of its own that fills an opening of another one. References `edgeBody` and `edge` name the picked
 * edge as {feature, path}, `edgeAfter` the step of that body it is read after, `material` what it is made of; Step::values has
 * `thickness` and `inset`. Its faces are `diffuser-1/outside`, `diffuser-1/inside` and `diffuser-1/side1` and up round it.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/kernel/kernel.h"

#include <string_view>

namespace eval::model_openings {

/** The new body in the opening (R-FEAT-033 C1, C2, C4). */
kernel::Result<Solid> diffuser(const Inputs &inputs);
/** Takes the edge, the body it is on and the material. */
void read_diffuser(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
/** The diffuser as a body of its own, named `Diffuser` and made of its material (C3). */
void place_diffuser(Plan &plan, Step step, std::string_view part);

} // namespace eval::model_openings
