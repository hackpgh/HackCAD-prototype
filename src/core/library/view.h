/**
 * @file
 * What a shell is told of a library (SCR-LIB-01): its parts for the rail and the settings of one size for the details.
 */
#pragma once

#include "core/json.h"
#include "core/library/part.h"
#include "core/library/spring.h"
#include "core/refusal.h"

#include <string_view>
#include <variant>

namespace library {

/** The parts of a library and the files that were refused: `library` in hc_schema.json. */
json::Value to_json(const Library &library);

/** A part with a spring as a mechanism that may be chosen, with its range: `lift_choice` in hc_schema.json (R-MOT-015 C4). */
json::Object choice_of(const Part &part, const Spring &spring);

/**
 * The size of a part that its picture shows and its details open with: the one in the middle of its list, which is neither the
 * smallest nor the largest. Empty for a part without sizes.
 */
std::string_view shown_size(const Part &part);

/**
 * The settings of a part in one size that people may change (its exposed ones, or all when it names none) and those that are locked,
 * with their values, and the part's file that a project keeps when it is inserted (R-LIB-004 C1, C5): `library_details` in hc_schema.json.
 * @param size empty for the part as its settings are
 */
std::variant<json::Value, core::Refusal> details_of(const Part &part, std::string_view size);

} // namespace library
