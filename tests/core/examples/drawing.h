// The module drawing (src/core/drawing/commands.cpp): a sheet of a block, a view moved and set, a cell of its title block typed
// over, and the sheet deleted.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set drawing() {
    return {"drawing", then(a_block(), {{"add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"first","layout":"plain","scale":1,)"
                                                       R"("views":[{"kind":"front","x":100,"y":150},{"kind":"top","x":100,"y":80},)"
                                                       R"({"kind":"iso","x":220,"y":150}],"date":"2026-12-22","drawnBy":"Sam"})"},
                                        {"move_view", R"({"sheet":"sheet-1","view":"front","x":110,"y":160})"},
                                        {"set_view", R"({"sheet":"sheet-1","view":"iso","hidden":true,"scale":0.5})"},
                                        {"set_title_cell", R"({"sheet":"sheet-1","cell":"material","text":"PLA"})"},
                                        {"delete_sheet", R"({"sheet":"sheet-1"})"}})};
}

} // namespace examples
