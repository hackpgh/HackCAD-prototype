/**
 * @file
 * The steps of sockets and test pieces (R-FEAT-024, R-FEAT-025), what holes for a part take from their fit
 * (R-FEAT-023), and what plan_of() takes from their features. Only steps.cpp, model_holes.cpp and the tests use this.
 *
 * A step with a fit has Step::references `fit` (its name) and `holds` (the body of the part that goes in, also in
 * Step::uses), and Step::values `gap`, looked up when the plan is made (C4, C5), and `tool`, the diameter of the
 * machine's tool when the part is milled. A socket has `depth` and references `keepHoles` (`yes`), the face it is cut
 * into as its pick and `body`. A test piece has `gap` as given and the number `index`, its place in the row.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_fits {

/** The pocket for a part in a flat face: the part's outline grown by the gap of its fit, to a depth (R-FEAT-024). */
kernel::Result<Solid> socket(const Inputs &inputs);

/** One test piece: a ring round the part, or a frame round a part that is not round, with its gap engraved (R-FEAT-025). */
kernel::Result<Solid> fit_piece(const Inputs &inputs);

/** The fit, the part and the gap of a step, when its feature names a `fit`: into references, values and uses. */
void take_fit(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** The diameter a hole for a part of its fit has (R-FEAT-023 C1, C2); a failure when the part is not there or not round. */
kernel::Result<double> fitted_diameter(const Inputs &inputs);

/** Takes the face, the part and the settings of a socket. */
void read_socket(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Takes the part, the fit, the gap and the place of a test piece. */
void read_fit_piece(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_fits
