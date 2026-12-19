// Examples of the commands of the module history (src/core/history/history.cpp): a block with a plane and a pull of its top, rolled
// back, a step switched off and on, the plane moved to the front, rolled to the end, and the pull
// given new settings as its panel would.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set history() {
    return {"history",
            then(a_block(),
                 {{"add_plane", R"({"part":"part-1","base":"top","offset":25})"},
                  {"add_push_pull", R"({"faces":[{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}],"distance":2})"},
                  {"roll_back", R"({"part":"part-1","at":"extrude-1"})"},
                  {"suppress_steps", R"({"features":["extrude-1"],"suppressed":true})"},
                  {"suppress_steps", R"({"features":["extrude-1"],"suppressed":false})"},
                  {"move_steps", R"({"features":["plane-1"],"before":"extrude-1"})"},
                  {"roll_back", R"({"part":"part-1","at":"end"})"},
                  {"replace_step", R"({"feature":"push_pull-1","type":"push_pull","settings":{"faces":[{"feature":"extrude-1",)"
                                   R"("path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}],"distance":3}})"}})};
}

} // namespace examples
