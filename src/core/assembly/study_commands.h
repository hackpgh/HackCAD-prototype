/**
 * @file
 * The commands that keep motion studies (R-MOT-008 C4, R-MOT-010): `add_study`, `edit_study` and `delete_studies`. They change what is
 * asked, never where a part stands.
 */
#pragma once

#include "core/commands.h"

#include <vector>

namespace assembly {

std::vector<core::Command> study_commands();

} // namespace assembly
