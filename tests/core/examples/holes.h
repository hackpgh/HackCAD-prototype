// Examples of the commands of the module holes (src/core/features/hole_commands.cpp): an M3 counterbore through the top of the
// block at two positions, changed to M4 and a depth, and a tapped M5 hole whose thread is modelled.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set holes() {
    const std::string top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    return {"holes",
            then(a_block(),
                 {{"add_hole", R"({"part":"part-1","kind":"counterbore","size":"M3","face":)" + top +
                                   R"(,"through":true,"positions":[{"x":5,"y":5},{"x":12,"y":5}]})"},
                  {"edit_hole", R"({"feature":"hole-1","size":"M4","through":false,"depth":"6 mm"})"},
                  {"add_hole", R"({"part":"part-1","kind":"tapped","size":"M5","face":)" + top +
                                   R"(,"depth":6,"thread":"modelled","positions":[{"x":30,"y":12}]})"}})};
}

} // namespace examples
