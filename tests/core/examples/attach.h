// Examples of the commands of the module attach (src/core/attach/commands.cpp, projection_commands.cpp, named_features.cpp and copies.cpp).
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set attach() {
    return {"attach",
            then(a_sketch(),
                 {
                     {"attach_sketch", R"({"feature":"sketch-1","attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}})"},
                     {"project_edges", R"({"feature":"sketch-1","edges":[{"feature":"extrude-1","path":"extrude-1/line-1/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"}]})"},
                     {"relink_edge", R"({"feature":"sketch-1","entity":"line-2","edge":{"feature":"extrude-1","path":"extrude-1/line-3/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"}})"},
                     {"tag_sketch", R"({"feature":"sketch-1","tags":["openings"," openings","case"]})"},
                     {"copy_sketch", R"({"from":"sketch-1","part":"part-1","attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}},"anchor":{"kind":"point","entity":"line-2","spot":"start"},"position":[2,-1],"rotation":1,"mirrored":true})"},
                     {"place_copy", R"({"feature":"sketch-2","position":[10,-5],"rotation":2})"},
                     {"break_link", R"({"feature":"sketch-1","entities":["line-2"]})"},
                     {"tag_sketch", R"({"feature":"sketch-1","tags":[]})"},
                     {"rename_feature", R"({"feature":"extrude-1","name":"Block"})"},
                     {"project_feature", R"({"feature":"sketch-1","named":"extrude-1","on":true})"},
                     {"project_feature", R"({"feature":"sketch-1","named":"extrude-1","on":false})"},
                 })};
}

} // namespace examples
