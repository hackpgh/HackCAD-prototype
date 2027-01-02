/**
 * @file
 * A board that a member traces on a photo (R-ELEC-039): from pixels to the measurements of a reference board.
 */
#pragma once

#include "core/json.h"

namespace core::electronics {

/**
 * What a traced photo says of a board (C2 to C5).
 * @param traced as `traced_board` of the schema has it: places in pixels from the upper left corner of the photo, y down
 * @return as `traced_board_answer` has it: what is missing or cannot be, the length by the ruler and, once the true length is typed, the
 *         board with the settings that `add_reference_board` takes
 */
json::Value traced_board(const json::Value &traced);

} // namespace core::electronics
