/**
 * @file
 * The view `placements`: the placings of the assembly in words, and how far each part is placed (R-ASM-011, R-ASM-012), for the panel,
 * the marks in the view and the totals.
 */
#pragma once

#include "core/assembly/placing.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <vector>

namespace assembly {

/** A placing as the views show it. */
json::Object shown(const core::Model &model, const Placing &placing);

std::vector<core::NamedView> placing_views();

} // namespace assembly
