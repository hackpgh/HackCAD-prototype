// The module tutorials (src/core/tutorials.cpp) has no commands, only the views `tutorials` and `tutorial`: its set is a project that
// one of them has something to say about, made by commands of other modules.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set tutorials() { return {"tutorials", a_sketch()}; }

} // namespace examples
