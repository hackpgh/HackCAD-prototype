/**
 * @file
 * What the extrude tool reads (R-FEAT-002 to R-FEAT-004): the views `face_name` and `matching_regions` of hc_query().
 */
#pragma once

#include "core/queries.h"

#include <vector>

namespace core::extrude_views {

/** The views of the module `extrude`. */
std::vector<NamedView> views();

} // namespace core::extrude_views
