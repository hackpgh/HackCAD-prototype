/**
 * @file
 * The view `lift_checks` (R-MOT-015, DLG-MOTION-06): whether the springs of each mechanism fit what it lifts, in words.
 */
#pragma once

#include "core/queries.h"

#include <vector>

namespace assembly {

std::vector<core::NamedView> lift_views();
/** The same view; it measures shapes. */
std::vector<core::ApartView> lift_apart_views();

} // namespace assembly
