/**
 * @file
 * The one spot where Z is set for everything that follows a height map (R-CAM-037 C21): the heights count from it, so Z set at another
 * spot, where the copper is higher or lower, moves every cut by that much. Everybody who tells a member to set Z takes the words from here.
 */
#pragma once

#include "core/cam/gcode_course.h"
#include "core/cam/job.h"
#include "core/cam/simulation.h"

#include <cstddef>
#include <string>

namespace core::cam {

// trace: R-CAM-037.C21
/** Names the spot and says when to set Z there. `by_itself`: the machine measures every other bit without anybody (measures_bits()). */
std::string same_spot_text(const Job &job, const std::string &setup, bool by_itself, Units units);
/** What to do when that spot cannot be touched. */
std::string spot_gone_text();
/** What stands in a file beside a stop for another bit that comes before a cut which follows the heights. */
std::string spot_again_text(const Job &job);

// trace: R-CAM-037.C26
/** Between which heights the copper was measured, always in mm too: `Lowest height -0.2 mm, highest 0.15 mm.`. */
std::string span_text(const Surface &surface, bool inches);

// trace: R-CAM-037.C21
/** Why a bit of this radius cannot touch the spot: a clamp stands there; empty when it is free. */
std::string spot_fault(const Program &program, std::size_t setup, double radius);

/** The heights that a cut of these steps follows; nothing when all are cut flat. */
const Surface *followed_in(const Course &course, std::size_t first, std::size_t last);

} // namespace core::cam
