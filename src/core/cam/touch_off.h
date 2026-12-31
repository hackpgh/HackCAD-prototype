/**
 * @file
 * Whether the place where somebody sets Z zero is still there when it has to be done (R-CAM-026 C9).
 */
#pragma once

#include "core/cam/gcode_course.h"
#include "core/cam/job.h"
#include "core/cam/playback.h"
#include "core/cam/program.h"

#include <vector>

namespace core::cam {

/** So far around the zero the blank has to be there as high as the zero, for a sheet of paper or a plate under the bit; in mm, assumed. */
inline constexpr double TOUCHED = 3;

/**
 * The first place in each setup where Z cannot be set by hand, because something before it cut that place away.
 * @param playback of the very same steps
 */
std::vector<Refused> cut_away(const Course &course, const Job &job, Playback &playback);

} // namespace core::cam
