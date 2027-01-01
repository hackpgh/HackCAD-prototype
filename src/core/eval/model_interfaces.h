/**
 * @file
 * The steps that the interface sketch of a joint makes in its two parts (R-SKT-045): a shape on one, and the cut that it goes into in the
 * other, larger by the gap of the fit. Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * The step in the still part has the settings; that in the other part reads them from there when the plan is made. The faces of the shape
 * are named as those of an extrude; the sides of the cut are `interface-2/wall/side`, as the drawing of the cut is not the one in the sketch.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_interfaces {

/** The shape, or the cut, on the body of the step. */
kernel::Result<Solid> interface_step(const Inputs &in);

/** Takes the regions of the sketch, the plane where the parts meet, the depth and the gap from the step that has the settings. */
void read_interface(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_interfaces
