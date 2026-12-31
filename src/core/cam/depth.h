#pragma once

/**
 * The one place from which the depth of a cut counts (R-CAM-040): the top of the blank, as it lies on the machine in its setup.
 * A member can measure it there before anything is cut, and the zero of the program is there unless somebody moves it to the
 * underside. A project keeps a typed depth below the top of the part instead, so that a pocket stays as deep as it was typed
 * when the blank gets another thickness; this is also what projects have that were made before.
 */

#include "core/cam/bit.h"
#include "core/cam/job.h"
#include "core/cam/workpiece.h"

namespace core::cam {

/** How far the top of the part lies below the top of the blank; more than nothing when the blank is thicker. */
double part_below(const Workpiece &piece);

/** How deep an operation goes below the top of the blank, by its settings or the model; nothing when that is not known yet. */
std::optional<double> shown_depth(const Model &model, const Workpiece &piece, const Operation &operation, const Bit *bit);

/**
 * Takes a depth that somebody typed, below the top of the blank, into the settings of an operation. The number that is shown
 * changes nothing, also when it is rounded: what was typed before stays, and what the model says stays with the model.
 * Returns why it cannot be, or nothing.
 */
std::string settle_depth(const Model &model, const Workpiece &piece, Operation &operation, double typed, const Bit *bit);

} // namespace core::cam
