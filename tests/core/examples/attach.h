// Examples of the commands of the module attach (src/core/attach/commands.cpp, projection_commands.cpp, named_features.cpp, copies.cpp and overlay_commands.cpp).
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
                     {"show_overlay", R"({"feature":"sketch-2","sketch":"sketch-1"})"},
                     {"place_overlay", R"({"feature":"sketch-2","overlay":"overlay-1","shift":[3,1],"rotation":1,"mirrored":true})"},
                     {"hide_overlay", R"({"feature":"sketch-2","overlay":"overlay-1","hidden":true})"},
                     {"copy_overlay", R"({"feature":"sketch-2","overlay":"overlay-1"})"},
                     {"show_overlay", R"({"feature":"sketch-2","sketch":"sketch-1"})"},
                     {"remove_overlay", R"({"feature":"sketch-2","overlay":"overlay-2"})"},
                     {"add_from_sketch", R"({"feature":"sketch-2","from":"sketch-1"})"},
                     {"break_link", R"({"feature":"sketch-1","entities":["line-2"]})"},
                     {"tag_sketch", R"({"feature":"sketch-1","tags":[]})"},
                     {"copy_sketch", R"({"linked":true,"from":"sketch-1","part":"part-1","attachment":{"plane":"top"},"position":[4,4]})"},
                     {"unlink_sketch", R"({"feature":"sketch-3"})"},
                     {"rename_feature", R"({"feature":"extrude-1","name":"Block"})"},
                     {"project_feature", R"({"feature":"sketch-1","named":"extrude-1","on":true})"},
                     {"project_feature", R"({"feature":"sketch-1","named":"extrude-1","on":false})"},
                 })};
}

} // namespace examples
