// The module print (src/core/print/): a block with the printer chosen, for the view `bed_check`; then the slot map of the views
// `slot_map`: the filament of slot 2, the block on that slot, its face 2 on slot 3, and the block printed twice.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set print() {
    return {"print", then(a_block(), {{"set_printer", R"({"printer":{"id":"prusa-mk4","name":"Prusa MK4","values":{"slip":0.2},)"
                                                      R"("buildVolume":{"x":250,"y":210,"z":220},"slots":1}})"},
                                                     {"set_filament", R"({"slot":2,"material":"PETG","colour":"#1F6FD6"})"},
                                                     {"set_slot", R"({"body":"extrude-1","slot":2})"},
                                                     {"set_slot", R"({"body":"extrude-1","face":2,"slot":3})"},
                                                     {"set_quantity", R"({"body":"extrude-1","quantity":2})"}})};
}

} // namespace examples
