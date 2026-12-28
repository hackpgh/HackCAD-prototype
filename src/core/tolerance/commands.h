/**
 * @file
 * The module `tolerance` (R-MACH-002, R-MACH-003): the commands `set_tolerance` for a size of the model and `set_sheet_tolerance`
 * for a dimension that only a sheet has, and the views `tolerance`, for what a panel shows of one size, and `tolerance_sizes`,
 * for the sizes of a part that can have one.
 */
#pragma once

#include "core/commands.h"
#include "core/drawing/dimension.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/refusal.h"
#include "core/tolerance/tolerance.h"

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::tolerance {

std::vector<Command> commands();
std::vector<NamedView> views();
std::vector<ApartView> apart_views();

/** A size that a tolerance can be given to. */
struct Sized {
    double value = 0;   ///< In mm, or degrees for an angle.
    bool angle = false;
    bool across = false; ///< A diameter, which can have a fit.
    std::string scope;  ///< The ID of the part whose parameters its values can use.
};

/** The size of a field of a feature; the reason when it cannot have a tolerance. */
std::variant<Sized, Refusal> sized(const Model &model, const std::string &feature, const std::string &field);

/** The size of a dimension that only a sheet has. */
Sized sized(const drawing::Measured &measured);

/** A tolerance as files keep it, with what it says for the size. */
struct Asked {
    json::Value kept; ///< Null for none.
    Tolerance tolerance;
};

/** What the arguments `type`, `upper`, `lower` and `code` ask for; the reason when a size cannot have it. */
std::variant<Asked, Refusal> asked(const Model &model, const Sized &size, const json::Value &args);

/** Whether a field is the size of a hole, so that only the codes for holes fit it (R-MACH-003 C6). */
bool is_hole(const Model &model, const std::string &feature);

} // namespace core::tolerance
