/**
 * @file
 * What a member sees of links and motors (R-MOT-001, R-MOT-002): the views `links`, `link_preview` and `drive_preview`.
 */
#pragma once

#include "core/assembly/motion_link.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <vector>

namespace assembly {

/** What the view `links` says of one link. */
json::Object link_shown(const core::Model &model, const MotionLink &link);

std::vector<core::NamedView> link_views();
/** `drive_preview`, which a running motor reads again and again. */
std::vector<core::ApartView> link_apart_views();

} // namespace assembly
