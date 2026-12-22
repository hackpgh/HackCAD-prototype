// Examples of the commands of the module flex (src/core/features/flex_commands.cpp): a second block beside the first, snap fits
// between them and one more hook, a living hinge between them made thicker, and a spring between them shown compressed.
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
                  {"edit_spring", R"({"feature":"spring-1","shown":"compressed"})"}})};
}

} // namespace examples
