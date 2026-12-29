/**
 * @file
 * What the shell reads about the dimensions of sheets (dimension_views.cpp): those of a sheet as the view `sheet` draws them,
 * `sheet_edges`, `dimension_of`, `dimension_at` and `import_plan`.
 */
#pragma once

#include "core/drawing/dimensions.h"
#include "core/drawing/sheet.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>
#include <optional>
#include <vector>

namespace core::drawing {

/** The dimensions of a sheet as the view `sheet` gives them. */
struct SheetDimensions {
    json::Array drawn;
    json::Array left_out; ///< The IDs of those that an export leaves out until somebody looks at them (R-DRW-004 C4, C8).
};

/**
 * The dimensions of a sheet on paper with their state (R-DRW-004). With `args.exported` those that are not found are left out
 * (C4). Nothing when it was stopped.
 */
std::optional<SheetDimensions> dimensions_json(const Evaluated &bodies, const Sheet &sheet, const json::Value &args, const std::function<bool()> &stop);

/** What the panel for geometric tolerances needs to know of a face, or of a tolerance that a sheet has (R-DRW-011). */
json::Value read_geometric_tolerance(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/**
 * `sheet_edges`, what can be picked in the flat views of a sheet; `dimension_of`, what picked edges measure; `dimension_at`, how
 * that is drawn with its label at a place, which needs no body; `import_plan`, what an import would add (R-DRW-005); and
 * `geometric_tolerance`.
 */
std::vector<NamedView> dimension_views();

/** Those that need bodies. */
std::vector<ApartView> dimension_apart_views();

} // namespace core::drawing
