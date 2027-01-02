/**
 * @file
 * The commands and the view of the height map of a job (R-CAM-037, DLG-CAM-06).
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::cam {

std::vector<Command> height_commands();
std::vector<NamedView> height_views();
std::vector<ApartView> height_apart_views();

} // namespace core::cam
