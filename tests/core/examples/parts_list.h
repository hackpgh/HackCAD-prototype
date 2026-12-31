// The module parts_list (src/core/library/parts_list.cpp) has no commands, only the views of the bill of materials: its set is
// what it counts, the parts that the examples of the library insert.
#pragma once

#include "example.h"
#include "library.h"

namespace examples {

inline Set parts_list() { return {"parts_list", library().commands}; }

} // namespace examples
