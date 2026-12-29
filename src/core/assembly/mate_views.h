/**
 * @file
 * The views `mates`, `mate_pick`, `mate_preview` and `mate_upkeep`: the joints of the assembly for the panel, the list and a drag.
 */
#pragma once

#include "core/queries.h"

#include <vector>

namespace assembly {

std::vector<core::NamedView> mate_views();
std::vector<core::ApartView> mate_apart_views();

} // namespace assembly
