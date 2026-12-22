/**
 * @file
 * The steps of print features that bend (R-FEAT-030 to R-FEAT-032): snap fits, living hinges and zigzag springs, and what
 * plan_of() takes from their features. Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * A snap fit stands on two bodies, as a lip does: hooks on one and the catches for them in the other. Both are laid out from
 * the body with the catches as it was before the snap fit, so that neither waits for the other. A living hinge and a spring
 * join two bodies into the first, as a combine does.
 *
 * The faces of a hook are `snap_fit-1/(hook1)/hold`, `…/barb`, `…/ramp`, `…/tip`, `…/back`, `…/front` and `…/root`; those of
 * its catch `snap_fit-1/(catch1)/hold`, `…/back`, `…/ramp` and `…/mouth`. The strip of a hinge has `living_hinge-1/(strip)/top`,
 * `…/bottom`, `…/root1` and `…/root2`; the bars of a spring `spring-1/(spring)/side0` and up.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/features/extrude.h"
#include "core/kernel/kernel.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace eval::model_flex {

/** Hooks on the body of the step and their catches in the other one (R-FEAT-030). */
kernel::Result<Solid> snap_fit(const Inputs &inputs);
/** Takes the two bodies, and the clearance and nozzle of the printer where the feature gives none. */
void read_snap_fit(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
/** The hooks onto the first body, the catches onto the other one, which is computed before. */
void place_snap_fit(Plan &plan, Step step, std::string_view part);

/** A thin strip on the bed that joins two bodies across the gap between them (R-FEAT-031). */
kernel::Result<Solid> living_hinge(const Inputs &inputs);
/** Takes the two bodies, and the nozzle of the printer. */
void read_living_hinge(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** A zigzag of bars that joins a moving body to a fixed one, with room for its travel (R-FEAT-032). */
kernel::Result<Solid> spring(const Inputs &inputs);
/** Takes the two bodies, the direction of travel, how it is shown, and the nozzle and print-in-place gap of the printer. */
void read_spring(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

// Shared by the steps of snap fits, hinges and springs (model_flex.cpp).

/** The unit vector along axis 0, 1 or 2 (x, y, z), pointing the way of `sign`. */
kernel::Vec3 axis(int index, double sign = 1);
/** The coordinate of a point along axis 0, 1 or 2. */
double along(const kernel::Vec3 &point, int index);
/** A point with its coordinate along axis 0, 1 or 2 set. */
kernel::Vec3 with(kernel::Vec3 point, int index, double coordinate);
/** The cross product. */
kernel::Vec3 cross(const kernel::Vec3 &a, const kernel::Vec3 &b);
/** Where a straight line from a point first meets the shape; nothing when it does not. */
kernel::Result<std::optional<double>> first_hit(const kernel::Shape &shape, const kernel::Vec3 &from, const kernel::Vec3 &way);
/** The closed outline through points, back to the first one. */
kernel::Outline polygon(const std::vector<kernel::Point2> &points);
/**
 * A closed outline in (u, v), where u runs along `u` and v along `v` from `origin`, extruded by `length` along u × v. The side
 * from piece i is named `id/(parts)/roles[i]`; the ends `…/start` and `…/end`.
 */
kernel::Result<features::Named> slab(const kernel::Outline &outline, const kernel::Vec3 &origin, const kernel::Vec3 &u,
                                     const kernel::Vec3 &v, double length, const std::string &id, const std::string &parts,
                                     const std::vector<std::string> &roles);
/** A body with a tool joined to it, faces named after both. */
kernel::Result<Solid> joined(const Solid &body, const features::Named &tool);
/** A setting of the printer into Step::values, unless the feature gives it; `otherwise` without a printer or that setting. */
void from_printer(Step &step, const core::Model &model, const std::string &name, const char *setting, double otherwise);
/** The first body into references["body"] and the second into `uses`; refused when one is missing or both are the same. */
void take_two(Step &step, const json::Object &params, const char *first, const char *second, const Plan &plan);

} // namespace eval::model_flex
