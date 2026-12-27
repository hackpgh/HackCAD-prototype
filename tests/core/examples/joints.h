// The module joints (src/core/joints/): a post on the end of a rail, the rail joined to it with a tenon, and the tenon made longer.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set joints() {
    return {"joints", then(a_block(), {{"add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":-40},"entities":[)"
                                                      R"({"id":"line-1","kind":"line","start":[40,0],"end":[80,0]},)"
                                                      R"({"id":"line-2","kind":"line","start":[80,0],"end":[80,20]},)"
                                                      R"({"id":"line-3","kind":"line","start":[80,20],"end":[40,20]},)"
                                                      R"({"id":"line-4","kind":"line","start":[40,20],"end":[40,0]}],"constraints":[]})"},
                                       {"add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],)"
                                                       R"("distance":80,"operation":"new_body"})"},
                                       {"add_joint", R"({"kind":"tenon","first":"extrude-2","second":"extrude-1","shoulder":4,"length":15})"},
                                       {"edit_joint", R"({"feature":"joint-1","length":"20 mm","gap":0.1})"}})};
}

} // namespace examples
