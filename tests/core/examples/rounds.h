// Examples of the commands of the module rounds (src/core/features/round_commands.cpp): two vertical edges of the block
// rounded as group A and a third taking its radius from A, the radius changed to a formula; then a top edge bevelled by two
// distances.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set rounds() {
    const auto edge = [](const char *a, const char *b) {
        return std::string(R"({"feature":"extrude-1","path":"extrude-1/)") + a + "+extrude-1/" + b + "\"}";
    };
    const auto top = std::string("region(line-1,line-2,line-3,line-4)/end");
    return {"rounds",
            then(a_block(),
                 {{"add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" + edge("line-1/side", "line-2/side") + "," +
                                     edge("line-2/side", "line-3/side") + R"(]},{"letter":"B","same":"A","edges":[)" +
                                     edge("line-3/side", "line-4/side") + R"(]}],"sizeA":2})"},
                  {"edit_fillet", R"({"feature":"fillet-1","sizeA":"1.5 mm","corners":"smooth"})"},
                  {"add_chamfer", R"({"part":"part-1","type":"two","groups":[{"letter":"A","edges":[)" +
                                      edge("line-4/side", top.c_str()) + R"(]}],"sizeA":1,"size2A":2})"},
                  {"edit_chamfer", R"({"feature":"chamfer-1","type":"angle","angleA":30,"chain":false})"}})};
}

} // namespace examples
