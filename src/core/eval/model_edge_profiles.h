/**
 * @file
 * The step of an edge profile (R-FEAT-026), and what plan_of() takes from its feature. Only steps.cpp, which lists it in
 * registry(), and the tests use this.
 *
 * Step::references has `regions` (of the profile's sketch, as an extrude has them, in the sketch's own coordinates),
 * `edgesBody` and `edges` (a JSON list of the paths of the picked edges), `operation`, `body` for Join and Cut, `fit`,
 * and `upsideDown` and `otherSide` (`yes`). Step::values has `inset` and, with a fit, `gap`.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_edge_profiles {

/** A closed profile run round chains of edges, as a cut, a join or a body of its own. */
kernel::Result<Solid> edge_profile(const Inputs &inputs);

/** Takes the profile, the edges, the operation, the fit and how the profile lies from the feature. */
void read_edge_profile(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_edge_profiles
