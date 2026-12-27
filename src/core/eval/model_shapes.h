/**
 * @file
 * The steps of revolve, sweep and loft (R-FEAT-005 to R-FEAT-007), and what plan_of() takes from their features.
 * Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * As an extrude, a step has its regions in Step::references as `regions` and where its sketch lies as `plane` or
 * `sketchFace`. A sketch that gives something else, the path of a sweep or a profile or guide of a loft, has its place
 * under its own prefix, such as `path.plane` or `profile-2.sketchFace`. Curves of a path or a guide are kept in the
 * coordinates of their sketch, as `{"line": [x0, y0, x1, y1]}`, `{"arc": [x0, y0, x1, y1, x2, y2]}` (through the
 * middle one) or `{"cubic": [eight numbers]}` (Bézier points), and are put in space when the step is computed.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/features/extrude.h"
#include "core/json.h"
#include "core/kernel/history.h"

#include <string>
#include <string_view>

namespace eval::model_shapes {

/** The solid that a revolve gives, by itself: before it is joined to a body, cut from it or kept of it. */
kernel::Result<features::Named> revolved(const Inputs &inputs);
/** Revolve: regions of a sketch turned about a line of it, or about its x or y axis. */
kernel::Result<Solid> revolve(const Inputs &inputs);
/** Takes the regions, the plane, the axis, the angle and the bodies of a revolve from its feature. */
void read_revolve(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Sweep: regions of a sketch, or a circle of `diameter`, moved along a path. */
kernel::Result<Solid> sweep(const Inputs &inputs);
/** Takes the profile, the path, how it is held and the bodies of a sweep from its feature. */
void read_sweep(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Loft: a solid through profiles in their order, along guide curves. */
kernel::Result<Solid> loft(const Inputs &inputs);
/** Takes the profiles, the guides and the bodies of a loft from its feature. */
void read_loft(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Curves in the coordinates of a sketch, as references keep them, put in space on its plane. */
kernel::Path path_on(const std::string &text, const kernel::Plane &plane);

/** A path or a guide that references keep under a name, in space: on the plane kept under the name and a dot. */
kernel::Result<kernel::Path> path_of(const Inputs &inputs, const std::string &name);

/**
 * Takes the path that a feature gives under a name, as `{"sketch", "curves"}`: its curves into references under the name,
 * where its sketch lies under the name and a dot. False, and a problem, when there is no such sketch.
 */
bool take_path(Step &step, const json::Object &params, const core::Model &model, const Plan &plan, const std::string &name);

} // namespace eval::model_shapes
