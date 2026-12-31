/**
 * @file
 * What a member sees of pairs of gears (R-MOT-003 to R-MOT-005): the views `gear_plan` and `mesh_check`, and what the view `links` says
 * of a link that is a pair.
 */
#pragma once

#include "core/assembly/motion_link.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <optional>
#include <vector>

namespace assembly {

/** Teeth, distance and motors of a pair, and the key of its check now; nothing when the link is no pair of gears. */
std::optional<json::Value> gears_shown(const core::Model &model, const MotionLink &link);

std::vector<core::NamedView> gear_views();
/** Both views; they measure picked faces and look at a full turn. */
std::vector<core::ApartView> gear_apart_views();

} // namespace assembly
