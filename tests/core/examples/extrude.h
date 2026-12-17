// Examples of the commands of the module extrude (src/core/features/extrude_commands.cpp).
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set extrude() { return {"extrude", then(a_block(), {{"edit_extrude", R"({"feature":"extrude-1","distance":12})"}})}; }

} // namespace examples
