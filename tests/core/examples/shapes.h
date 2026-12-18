// Examples of the commands of the module shapes (src/core/features/shape_commands.cpp): a sketch with a square and a construction
// line, the square turned about the line and the turn changed, a circle swept along a side of the square on the top of the block and
// changed, and a loft from the square to itself, changed.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set shapes() {
    const char *top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    const char *square = R"("line-1+line-2+line-3+line-4")";
    return {"shapes",
            then(a_block(),
                 {{"add_sketch", R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[10,0]},)"
                                 R"({"id":"line-2","kind":"line","start":[10,0],"end":[10,5]},)"
                                 R"({"id":"line-3","kind":"line","start":[10,5],"end":[0,5]},)"
                                 R"({"id":"line-4","kind":"line","start":[0,5],"end":[0,0]},)"
                                 R"({"id":"line-5","kind":"line","start":[-5,0],"end":[-5,10],"construction":true}],"constraints":[]})"},
                  {"add_revolve", std::string(R"({"part":"part-1","sketch":"sketch-1","regions":[)") + square + R"(],"angle":180})"},
                  {"edit_revolve", R"({"feature":"revolve-1","axis":"line-5","angle":360,"operation":"join"})"},
                  {"add_sweep", std::string(R"({"part":"part-1","diameter":2,"path":{"sketch":"sketch-1","curves":["line-1","line-2"]},"followFace":)") +
                                    top + "}"},
                  {"edit_sweep", std::string(R"({"feature":"sweep-1","sketch":"sketch-1","regions":[)") + square + R"(],"upright":true})"},
                  {"add_loft", std::string(R"({"part":"part-1","profiles":[{"sketch":"sketch-1","region":)") + square +
                                   R"(},{"sketch":"sketch-1","region":)" + square + R"(}],"operation":"new_body"})"},
                  {"edit_loft", R"({"feature":"loft-1","guides":[{"sketch":"sketch-1","curves":["line-5"]}]})"}})};
}

} // namespace examples
