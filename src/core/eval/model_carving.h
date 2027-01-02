/**
 * @file
 * The step of a relief from a depth picture (R-CAM-031): a body of its own, which lies on the XY plane, or on a flat or round face of
 * another body. steps.cpp lists it in registry().
 *
 * Step::data is the depth picture as core::carving::kept_text() writes it. Step::values has the sizes, `x`, `y` and `angle`;
 * Step::references `high` (`white` or `black`), `raised`, and for a face `face`, `faceBody`, `after` and `at`.
 */
#pragma once

#include "core/carving/depths.h"
#include "core/carving/poles.h"
#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string>
#include <string_view>

namespace eval::model_carving {

inline constexpr std::string_view TYPE = "carved_relief";

/** Makes the body. */
kernel::Result<Solid> carved_relief(const Inputs &inputs);
/** Why the settings of a step of this type cannot be (R-CAM-031 C6, C7); empty when they can, or when that is not known yet. */
std::string problem_of(const Step &step);
/** Takes the picture, the settings and the face from the feature. */
void read_carved_relief(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_carving
