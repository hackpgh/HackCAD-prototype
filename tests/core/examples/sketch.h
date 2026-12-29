// Examples of the commands of the module sketch (src/core/sketch/commands.cpp and dimension_commands.cpp).
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set sketch() {
    return {"sketch",
            then(a_sketch(),
                 {
                     {"drag_sketch", R"({"feature":"sketch-1","entity":"point-1","to":[1,2]})"},
                     {"draw_shape", R"({"feature":"sketch-1","shape":"line","points":[[5,5],[25,15]],"values":[null],"automatic":false,"reach":1})"},
                     {"add_rule", R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-2"}],"value":25})"},
                     {"change_rule", R"({"feature":"sketch-1","rule":"c-1","value":30})"},
                     {"place_label", R"({"feature":"sketch-1","rule":"c-1","at":[4,-12]})"},
                     {"lock_position", R"({"feature":"sketch-1","items":[{"entity":"line-2"}]})"},
                     {"set_origin", R"({"feature":"sketch-1","x":10,"y":5})"},
                     {"set_origin", R"({"feature":"sketch-1","x":"4 * 5","y":2.5})"},
                     {"set_origin", R"({"feature":"sketch-1"})"},
                     {"hide_rules", R"({"feature":"sketch-1","rules":["c-1"],"hidden":true})"},
                     {"remove_rules", R"({"feature":"sketch-1","rules":["c-1"]})"},
                     {"set_construction", R"({"feature":"sketch-1","entities":["line-2"],"construction":true})"},
                     {"edit_sketch", R"({"feature":"sketch-1","tool":"offset","entities":["line-2"],"points":[[0,20]],"size":3,"reach":1})"},
                     {"draw_shape", R"({"feature":"sketch-1","shape":"circle","points":[[50,50],[60,50]],"values":[20],"automatic":false})"},
                     {"restate_rule", R"({"feature":"sketch-1","rule":"c-5","type":"radius"})"},
                     {"draw_shape", R"({"feature":"sketch-1","shape":"rectangle","points":[[100,100],[140,120]],"values":[40,20],"automatic":false})"},
                     {"set_corners", R"({"feature":"sketch-1","entity":"line-5","preset":"all","value":"r_corner","create":[{"name":"r_corner","formula":"3 mm"}]})"},
                     {"set_corners", R"({"feature":"sketch-1","entity":"line-5","own":0})"},
                     {"set_corners", R"({"feature":"sketch-1","entity":"line-5","group":"B","finish":"chamfer","value":2})"},
                     {"draw_shape", R"({"feature":"sketch-1","shape":"polygon","points":[[200,0],[220,0]],"sides":6,"values":[null],"automatic":false})"},
                     {"set_polygon_sides", R"({"feature":"sketch-1","entity":"circle-23","sides":8})"},
                     {"turn_polygon", R"({"feature":"sketch-1","entity":"circle-23","angle":0.5})"},
                     {"add_sketch_text", R"({"feature":"sketch-1","words":"STOP","height":"5 mm","at":[2,200],"align":"left","turn":30})"},
                     {"edit_sketch_text", R"({"feature":"sketch-1","text":"line-32","words":"HOLD","height":6,"turn":0})"},
                     {"delete_sketch_text", R"({"feature":"sketch-1","text":"line-32"})"},
                     {"add_sketch_pattern", R"({"feature":"sketch-1","entities":["line-2"],"count":"2 + 1","spacing":"40 mm","angle":90})"},
                     {"change_sketch_pattern", R"({"feature":"sketch-1","pattern":"pattern-1","count2":2,"spacing2":60,"line2":"line-5"})"},
                     {"change_sketch_pattern", R"({"feature":"sketch-1","pattern":"pattern-1","circular":true,"total":180,"about":[-90,0]})"},
                     {"break_pattern_link", R"({"feature":"sketch-1","entity":"line-33"})"},
                     {"delete_sketch_pattern", R"({"feature":"sketch-1","pattern":"pattern-1"})"},
                 })};
}

} // namespace examples
