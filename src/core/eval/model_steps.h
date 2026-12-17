/**
 * @file
 * The steps of the extrude and of push-pull (R-FEAT-001 to R-FEAT-003), and what plan_of() takes from their features.
 * Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * An extrude of a sketch has the regions it extrudes in Step::references as `regions`, worked out from the sketch when
 * the plan is made, and the plane of the sketch as `plane`, or the face it lies on as `sketchFace` with the body that
 * has it as `sketchBody`, which is found when the step is computed. A block, as files before sketches have them, has
 * `width` and `depth` instead.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/features/extrude.h"

#include <string>
#include <string_view>
#include <vector>

namespace eval::model_steps {

/** The extrude: of a block, or of regions of a sketch, on its own or joined, cut or intersected with a body. */
kernel::Result<Solid> extrude(const Inputs &inputs);

/** Takes the regions, the plane, the settings and the bodies of an extrude from its feature. */
void read_extrude(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** A body of its own for a new body; onto the body it works on for Join, Cut and Intersect. */
void place_extrude(Plan &plan, Step step, std::string_view part);

/** Push-pull: the picked faces move along their normals by `distance`. */
kernel::Result<Solid> push_pull(const Inputs &inputs);

/** Takes the faces of a push-pull and the body that has them. */
void read_push_pull(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** The regions of `references["regions"]` on a plane, as the extrude takes them. */
std::vector<features::Region> regions_from(const std::string &text, const kernel::Plane &plane);

} // namespace eval::model_steps
