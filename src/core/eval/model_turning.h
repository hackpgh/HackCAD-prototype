/**
 * @file
 * The step that turns a square blank to its half profile, as on a lathe (R-WOOD-013), and the plane that such a profile is drawn
 * on: through the axis of the blank, with 0,0 at its top end, X out from the axis and Y along it towards that end. Only steps.cpp,
 * which lists the types in registry(), core/attach, which places the sketch, the module `turning` and the tests use this.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/kernel/face.h"
#include "core/model.h"

#include <string>
#include <string_view>
#include <variant>

namespace eval::model_turning {

/** The type of the step. */
inline constexpr const char *TYPE = "turning";

/** A square blank and the plane through its axis, in mm. */
struct Blank {
    kernel::Plane plane;
    double side = 0, length = 0;
};

/**
 * The blank that a body starts as, or why it is none. `facing` says which side of it the profile is drawn from: `up`, `down`,
 * `left` or `right`, as the blank lies on its stock. The top end is where its length starts; of a blank that stands, the upper end.
 */
std::variant<Blank, std::string> blank_of(const Plan &plan, std::string_view body, std::string_view facing);

/** The side of a body cut from a stock that a direction points away from; `up` for an end. */
std::string facing_of(const Body &body, const kernel::Vec3 &normal);

/** The blank with all that is outside the turned profile taken off; it stays square above `square` (C4, C5). */
kernel::Result<Solid> turn(const Inputs &inputs);

/** Takes the profile, its plane and the blank; refused with what is wrong with the profile (C6). */
void read_turning(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_turning
