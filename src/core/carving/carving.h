/**
 * @file
 * The module `carving`: reliefs from depth pictures (R-CAM-031) and depth pictures of models (R-CAM-032).
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::carving {

std::vector<Command> commands();
std::vector<NamedView> views();
std::vector<ApartView> apart_views();

} // namespace core::carving
