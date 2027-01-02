/**
 * @file
 * What was found of two bodies as JSON: the check for interference (R-ASM-009) and that of a motion (R-MOT-009) tell it alike.
 */
#pragma once

#include "core/assembly/interference.h"
#include "core/json.h"

#include <string>
#include <utility>
#include <vector>

namespace assembly {

json::Value point_json(const Vec3 &at);
json::Object pair_json(const Pair &pair);
json::Object overlap_json(const Overlap &one);
json::Value overlaps_json(const std::vector<Overlap> &all);
json::Value unchecked_json(const std::vector<Unchecked> &all);
/** Where placed parts stand, by their ID. */
json::Value stand_json(const std::vector<std::pair<std::string, At>> &all);

} // namespace assembly
