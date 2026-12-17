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
                     {"hide_rules", R"({"feature":"sketch-1","rules":["c-1"],"hidden":true})"},
                     {"remove_rules", R"({"feature":"sketch-1","rules":["c-1"]})"},
                     {"set_construction", R"({"feature":"sketch-1","entities":["line-2"],"construction":true})"},
                     {"edit_sketch", R"({"feature":"sketch-1","tool":"offset","entities":["line-2"],"points":[[0,20]],"size":3,"reach":1})"},
                     {"draw_shape", R"({"feature":"sketch-1","shape":"circle","points":[[50,50],[60,50]],"values":[20],"automatic":false})"},
                     {"restate_rule", R"({"feature":"sketch-1","rule":"c-5","type":"radius"})"},
                 })};
}

} // namespace examples
