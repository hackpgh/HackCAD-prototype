// The module print (src/core/print/): a block with the printer chosen, for the view `bed_check`; then the slot map of the views
// `slot_map`: the filament of slot 2, the block on that slot, its face 2 on slot 3, and the block printed twice; then printed,
// lying on its bottom, packed on one plate and moved there.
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
                                                     {"set_quantity", R"({"body":"extrude-1","quantity":2})"},
                                                     {"set_process", R"({"bodies":["extrude-1"],"process":"print"})"},
                                                     {"set_orientation", R"({"body":"extrude-1","down":[0,0,-1]})"},
                                                     {"set_plates", R"({"packing":{"fingerprint":"0","leftOff":[],"plates":[{"material":"PETG",)"
                                                                    R"("edge":5,"bodies":[{"body":"extrude-1","copy":1,"x":5,"y":5,"width":20,)"
                                                                    R"("depth":20,"turned":false,"at":[1,0,0,0,1,0,0,0,1,5,5,0]}]}]}})"},
                                                     {"move_on_plate", R"({"body":"extrude-1","copy":1,"x":40,"y":30})"}})};
}

} // namespace examples
