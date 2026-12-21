// The module print (src/core/print/bed_check.cpp) has no commands, only the view `bed_check`: its set is what it checks, a block
// with the printer chosen, made by commands of other modules.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set print() {
    return {"print", then(a_block(), {{"set_printer", R"({"printer":{"id":"prusa-mk4","name":"Prusa MK4","values":{"slip":0.2},)"
                                                      R"("buildVolume":{"x":250,"y":210,"z":220},"slots":1}})"}})};
}

} // namespace examples
