/**
 * @file
 * The module `board_milling` (R-CAM-035, R-CAM-036): `import_board` makes a part with copper from the files of its layers and the job
 * that mills it, `add_board_job` the job for a board that is there; the view `board_import` says what the files hold before that, and
 * `board_milling` what an isolation does.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/milled_board.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>
#include <vector>

namespace core::cam {

std::vector<Command> board_commands();
std::vector<NamedView> board_views();
std::vector<ApartView> board_apart_views();

/** The view `mill_board` in the schema, in project_board_view.cpp. */
json::Value mill_board_view(const Model &model, const json::Value &args, const std::function<bool()> &stop);
/** What of a board no operation makes, as `left_out` in the schema; places are in the model or on the board. */
/** What the jobs say about their board of the project: its layout, how they stand to it, and the others to choose from when it was deleted. */
json::Value source_json(const Model &model, const Job &job);
json::Array left_json(const Model &model, const Job &job, const BoardCopper &source, bool in_model);

/** The layers as `command:import_board` in the schema has them. */
struct BoardLayers;
BoardLayers layers_in(const json::Value &args);

} // namespace core::cam
