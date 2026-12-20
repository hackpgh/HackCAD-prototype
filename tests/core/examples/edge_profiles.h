// Examples of the commands of the module edge_profiles (src/core/features/edge_profile_commands.cpp): a square profile on the
// front plane cut round the four top edges of the block, then turned to join upside down with a clearance and moved in.
#pragma once

#include "example.h"
#include "start.h"

#include <string>

namespace examples {

inline Set edge_profiles() {
    const auto top = [](const char *side) {
        return std::string(R"({"feature":"extrude-1","path":"extrude-1/)") + side +
               "/side+extrude-1/region(line-1,line-2,line-3,line-4)/end\"}";
    };
    return {"edge_profiles",
            then(a_block(),
                 {{"add_sketch", R"({"part":"part-1","attachment":{"plane":"front","offset":0},"entities":[)"
                                 R"({"id":"line-1","kind":"line","start":[0,0],"end":[1,0]},{"id":"line-2","kind":"line","start":[1,0],"end":[1,1]},)"
                                 R"({"id":"line-3","kind":"line","start":[1,1],"end":[0,1]},{"id":"line-4","kind":"line","start":[0,1],"end":[0,0]}],)"
                                 R"("constraints":[]})"},
                  {"add_edge_profile", R"({"part":"part-1","sketch":"sketch-1","edges":[)" + top("line-1") + "," + top("line-2") + "," +
                                           top("line-3") + "," + top("line-4") + R"(],"operation":"cut"})"},
                  {"edit_edge_profile", R"({"feature":"edge_profile-1","operation":"join","upsideDown":true,"fit":"clearance","inset":"0.5 mm"})"}})};
}

} // namespace examples
