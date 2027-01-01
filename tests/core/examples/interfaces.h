// The module assembly (src/core/assembly/): a pin on one of two blocks and its hole in the other, from one sketch where they meet.
#pragma once

#include "example.h"

#include <string>
#include <vector>

namespace examples {

/** Goes on after the other examples of the module; the numbers are the first free ones of the parts, the blocks, the placed parts and the joints. */
inline std::vector<Example> interfaces(int part, int block, int place, int mate, int sketch) {
    const auto text = [](const char *kind, int number) { return "\"" + std::string(kind) + std::to_string(number) + "\""; };
    const auto side = [&](int more, const char *which) {
        const auto name = "extrude-" + std::to_string(block + more);
        return R"({"place":)" + text("inst-", place + more) + R"(,"on":"face","name":{"feature":")" + name + R"(","path":")" + name +
               "/region(line-1,line-2,line-3,line-4)/" + which + "\"}}";
    };
    std::vector<Example> list;
    for (int more = 0; more < 2; ++more) {
        list.push_back({"create_part", R"({"name":"Half )" + std::to_string(more + 1) + "\"}"});
        list.push_back({"add_extrude", R"({"part":)" + text("part-", part + more) + R"(,"width":60,"depth":40,"distance":20})"});
        list.push_back({"insert_instance", R"({"part":)" + text("part-", part + more) + R"(,"at":[1,0,0,0,1,0,0,0,1,0,900,)" + std::to_string(20 * more) + "]}"});
    }
    list.push_back({"add_mate", R"({"type":"fastened","name":"Halves","still":)" + side(0, "end") + R"(,"moving":)" + side(1, "start") + "}"});
    list.push_back({"add_interface_sketch", R"({"mate":)" + text("mate-", mate) + "}"});
    list.push_back({"draw_shape", R"({"feature":)" + text("sketch-", sketch) + R"(,"shape":"circle","points":[[0,0],[5,0]]})"});
    list.push_back({"add_interface", R"({"sketch":)" + text("sketch-", sketch) + R"(,"adds":"still","depth":"=6 mm","fit":"slip"})"});
    list.push_back({"edit_interface", R"({"feature":"interface-1","adds":"moving","depth":5,"gap":0.3})"});
    return list;
}

} // namespace examples
