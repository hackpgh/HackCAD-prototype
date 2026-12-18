// The module measure (src/core/measure_views.cpp) has no commands, only the view `measure`: its set is what it measures, a block
// with a sketch, made by commands of other modules.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set measure() { return {"measure", a_sketch()}; }

} // namespace examples
