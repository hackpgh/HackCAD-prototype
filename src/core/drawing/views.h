/**
 * @file
 * The module `drawing` (A-DRW-1, M-DRW-1): its commands, which keep the sheets of a document (commands.cpp), and its views, which
 * plan a new sheet and draw one (views.cpp), with those of its dimensions (dimension_commands.cpp, dimension_views.cpp). A sheet
 * keeps where its views are and at what scale; their lines are computed when it is read, and kept by the keys of the bodies
 * (R-DRW-002 C7, R-DRW-003 C4).
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>
#include <vector>

namespace core::drawing {

/** The commands `add_sheet`, `move_view`, `set_view`, `remove_view`, `set_title_cell` and `delete_sheet`, and those of dimensions. */
std::vector<Command> commands();

/** The views `sheet_plan`, `sheet` and `sheets`, and those of dimensions. */
std::vector<NamedView> views();

/** `sheet_plan` and `sheet`, which views() has too, as they are read apart. */
std::vector<ApartView> apart_views();

/** Where the views of a new sheet would go (R-DRW-001), as the view `sheet_plan` gives it. */
json::Value read_sheet_plan(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/** A sheet with the lines of its views on paper (R-DRW-002, R-DRW-003), as the view `sheet` gives it. */
json::Value read_sheet(const Model &model, const json::Value &args, const std::function<bool()> &stop);

} // namespace core::drawing
