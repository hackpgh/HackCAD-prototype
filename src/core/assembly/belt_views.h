#pragma once

/**
 * @file
 * What a member sees of belts between pulleys (R-MOT-006): the view `belt_plan`, and what the view `links` says of a belt drive.
 */

#include "core/assembly/motion_link.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <optional>
#include <vector>

namespace assembly {

/** The length, the plane and the contact of a belt as its pulleys stand now; nothing when the link has no pulleys. */
std::optional<json::Value> belt_shown(const core::Model &model, const MotionLink &link);

std::vector<core::NamedView> belt_views();
/** The same view; it looks for parts in the way of the belt. */
std::vector<core::ApartView> belt_apart_views();

} // namespace assembly
