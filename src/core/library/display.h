/**
 * @file
 * A display that a member measures (R-ELEC-038, DLG-ELEC-08): where its picture is, what still lacks, and its part file.
 */
#pragma once

#include "core/json.h"

namespace library {

/** The shelf of finished boards and displays, as in the catalogue. */
inline constexpr auto DISPLAY_SHELF = "boards";

/**
 * What is known of a display that somebody measures (C3 to C6).
 * @param described as `measured_display` of the schema has it
 * @return as `measured_display_answer` has it: the first missing measure, what cannot be and by how much, where the middle of the picture
 *         is, and the file once it is complete
 */
json::Value measured_display(const json::Value &described);

} // namespace library
