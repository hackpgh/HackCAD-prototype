/**
 * @file
 * The module `cam` (R-CAM-001 to R-CAM-004, A-CAM-1): the jobs of a project with their setups and operations, changed by commands, and
 * the views `jobs` and `job_plan`, which work out sizes, places, reasons and the key of a job from the model. Machines are not in the
 * project: whoever asks gives their profiles (core/cam/machine.h).
 */
#pragma once

#include "core/cam/placement.h"
#include "core/commands.h"
#include "core/queries.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** The table of the module. */
std::vector<Command> commands();
std::vector<NamedView> views();
std::vector<ApartView> apart_views();

/** The view `bit_choice` (R-CAM-006 to R-CAM-008): `query:bit_choice` and `view:bit_choice` in the schema. */
json::Value bit_choice(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/** The view `toolpaths` (R-CAM-009 to R-CAM-012): `query:toolpaths` and `view:toolpaths` in the schema. */
json::Value toolpaths(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/**
 * Finds what an operation cuts in the body as it is now and brings its names up to date.
 * @return why it cannot be cut: a face or an edge that is gone, or one that is only likely the same (R-HIST-005 C4)
 */
std::optional<std::string> renew_geometry(const Model &model, const std::string &body, json::Array &geometry);

} // namespace core::cam
