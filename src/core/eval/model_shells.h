/**
 * @file
 * The steps of shells and drafts (R-FEAT-013 to R-FEAT-015), and what plan_of() takes from their features. Only steps.cpp,
 * which lists them in registry(), model_reads.cpp, for the extent through all layers, and the tests use this.
 *
 * A shell works on `body` and picks the faces it leaves open (`faces`, none for a closed hollow). Step::values has `wall`,
 * of two layers also `gap`, `liner` and `ribs`; Step::references has `side` (`outside`) and `layers` (`2`).
 * A draft works on the body of its faces. Its picks are the faces that lean, then the face of `pull` and the face of
 * `neutral`, where they are faces; Step::references has `faces` (how many lean), `pull` (`face` or an origin plane),
 * `neutral` (`face`) and `flip` (`yes`); Step::values has `angle` and, of an origin plane, `offset`.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <optional>
#include <string_view>

namespace eval::model_shells {

/** Hollows the body to a wall, of one layer or of two (R-FEAT-013, R-FEAT-014). */
kernel::Result<Solid> shell(const Inputs &inputs);

/** Leans faces of the body against the pull direction (R-FEAT-015). */
kernel::Result<Solid> draft(const Inputs &inputs);

/** Takes the body, the open faces and the settings of a shell. */
void read_shell(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Takes the faces, the pull direction, the neutral plane and the settings of a draft. */
void read_draft(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/**
 * How deep a cut goes through all layers of the last shell of two layers on a body before it, as wall + gap + liner
 * (R-FEAT-014 C4); nothing when the body has none.
 */
std::optional<double> through_layers(const Plan &plan, std::string_view body);

} // namespace eval::model_shells
