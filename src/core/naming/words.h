/**
 * @file
 * Names in words for people (R-HIST-006.C3): "Top face", "Edge between Top face and Side 3".
 */
#pragma once

#include "core/kernel/anatomy.h"

#include <string>
#include <string_view>

namespace naming {

/** What a part is called on the screen. It tells parts of one body apart mostly, not always: commands take the name itself. */
std::string words(kernel::Part part, std::string_view path);

/** "Extrude 3" for `extrude-3`: the name that a step gets, for one that is no longer there to ask. */
std::string words_for_step(std::string_view id);

} // namespace naming
