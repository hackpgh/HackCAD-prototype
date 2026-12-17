// Examples of the commands of the module extrude (src/core/features/extrude_commands.cpp): a block, a region of a sketch on its
// top joined to it, its top pulled and the pull changed.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set extrude() {
    const char *top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    return {"extrude",
            then(a_block(),
                 {{"edit_extrude", R"({"feature":"extrude-1","distance":12})"},
                  {"add_sketch", std::string(R"({"part":"part-1","attachment":{"face":)") + top +
                                     R"(},"entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[10,0]},)"
                                     R"({"id":"line-2","kind":"line","start":[10,0],"end":[10,5]},)"
                                     R"({"id":"line-3","kind":"line","start":[10,5],"end":[0,5]},)"
                                     R"({"id":"line-4","kind":"line","start":[0,5],"end":[0,0]}],"constraints":[]})"},
                  {"add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":"3 mm",)"
                                  R"("operation":"join","taper":2})"},
                  {"edit_extrude", R"({"feature":"extrude-2","direction":"two_distances","distance2":1})"},
                  {"add_push_pull", std::string(R"({"faces":[)") + top + R"(],"distance":2})"},
                  {"edit_push_pull", R"({"feature":"push_pull-1","distance":-1})"}})};
}

} // namespace examples
