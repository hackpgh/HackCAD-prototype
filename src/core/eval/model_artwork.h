/**
 * @file
 * The step of text, drawings, sketches and scales on a face (R-FEAT-027 to R-FEAT-029). steps.cpp lists it in registry().
 *
 * It works on the body of the face it picks first; a scale from a round opening picks that edge second. Step::references has `source`
 * (`text`, `drawing`, `sketch` or `scale`), `raise` and `through` (`yes`), `at` for a face that is not flat, `data` and what else its
 * source needs; Step::data the kept outlines; Step::values the sizes, with `x`, `y`, `angle`, and the printer's `nozzle`.
 */
#pragma once

#include "core/artwork/outlines.h"
#include "core/artwork/scale.h"
#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_artwork {

inline constexpr std::string_view TYPE = "artwork";

/** Why a drawing without a closed outline makes nothing. */
inline constexpr const char *NOTHING_CLOSED = "This drawing has no closed outline yet: close its gaps in the program that made it.";

/** Artwork laid on a plane that touches the face. */
struct Laid {
    kernel::Plane plane;
    core::artwork::Shapes shapes;
    bool flat = true; ///< Whether the whole face lies in the plane.
    std::vector<std::pair<kernel::Point2, kernel::Point2>> open; ///< The ends of the outlines of a drawing that do not meet, on the plane.
};
/** The outlines where the settings put them, on the face that the step picks first. */
kernel::Result<Laid> laid(const Inputs &inputs);

/** The sizes of the scale of a step. */
core::artwork::Rule rule_of(const Step &step);
/** Raises the outlines from the face or sinks them into it. */
kernel::Result<Solid> artwork(const Inputs &inputs);
/** Takes the face, the outlines and the place from the feature. */
void read_artwork(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_artwork
