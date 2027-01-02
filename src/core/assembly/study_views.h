/**
 * @file
 * The views of motion studies: what is stored, what came of a run, what hit what on the way, and whether a result is still right.
 */
#pragma once

#include "core/queries.h"

#include <vector>

namespace assembly {

std::vector<core::NamedView> study_views();
/** Those that run a study; they take seconds. */
std::vector<core::ApartView> study_apart_views();

} // namespace assembly
