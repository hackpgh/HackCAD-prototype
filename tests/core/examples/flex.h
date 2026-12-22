// Examples of the commands of the module flex (src/core/features/flex_commands.cpp): a second block beside the first, snap fits
// between them and one more hook, a living hinge between them made thicker, a spring between them shown compressed, a diffuser
// round the top of the first made thicker (it fills no opening there: the example checks the document), and a lip between them.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set flex() {
    return {"flex",
            then(a_block(),
                 {{"add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"},
                  {"add_snap_fit", R"({"part":"part-1","hook":"extrude-2","catch":"extrude-1","number":2,"width":8})"},
                  {"edit_snap_fit", R"({"feature":"snap_fit-1","number":3,"overlap":"0.6 mm"})"},
                  {"add_living_hinge", R"({"part":"part-1","first":"extrude-1","second":"extrude-2","thickness":0.5})"},
                  {"edit_living_hinge", R"({"feature":"living_hinge-1","thickness":0.6})"},
                  {"add_spring", R"({"part":"part-1","moving":"extrude-2","fixed":"extrude-1","travel":5,"turns":4,"direction":"-z"})"},
                  {"edit_spring", R"({"feature":"spring-1","shown":"compressed"})"},
                  {"add_diffuser", R"({"part":"part-1","edge":{"feature":"extrude-1","path":"extrude-1/line-1/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"},"inset":0.3})"},
                  {"edit_diffuser", R"({"feature":"diffuser-1","thickness":1.5})"},
                  {"add_lip", R"({"part":"part-1","lip":"extrude-1","groove":"extrude-2"})"}})};
}

} // namespace examples
