/**
 * @file
 * The step of an inlay (R-WOOD-015): a pocket in the body of the face it picks, and the insert that goes into it, a body of its own.
 * steps.cpp lists it in registry().
 *
 * It takes its shape as the step of artwork does (model_artwork.h), from a sketch or a drawing. Step::references has `side`
 * (`pocket` or `insert`), `operation` (`pocket`) of the pocket, `process` (`cnc`) of the insert, `stock` with the stock of the insert
 * as the project keeps it, and `units`; Step::values `depth`, `gap` and `bit`, which is missing when the largest that fits is meant.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_inlay {

inline constexpr std::string_view TYPE = "inlay";

/** Cuts the pocket, or makes the insert. */
kernel::Result<Solid> inlay(const Inputs &inputs);
/** Takes the shape, the fit and the stock from the feature. */
void read_inlay(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
/** Puts the pocket onto its body and the insert into the plan as a body of its own. */
void place_inlay(Plan &plan, Step step, std::string_view part);

} // namespace eval::model_inlay
