// The module exchange (src/core/exchange/) has no commands, only the view `export`: its set is a block and a sketch made by other modules.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set exchange() { return {"exchange", a_sketch()}; }

} // namespace examples
