/**
 * @file
 * The module `board_milling` (R-CAM-035, R-CAM-036): `import_board` makes a part with copper from the files of its layers and the job
 * that mills it, `add_board_job` the job for a board that is there; the view `board_import` says what the files hold before that, and
 * `board_milling` what an isolation does.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::cam {

std::vector<Command> board_commands();
std::vector<NamedView> board_views();
std::vector<ApartView> board_apart_views();

/** The layers as `command:import_board` in the schema has them. */
struct BoardLayers;
BoardLayers layers_in(const json::Value &args);

} // namespace core::cam
