// The module assembly (src/core/assembly/): a motor snapped to the end of a rail with its pulley, and a belt from there round an idler
// that pulls a clamp along the rail.
#pragma once

#include "example.h"

#include "core/json.h"
#include "core/library/part.h"

namespace examples {

/** Goes on after the other examples of the module; the numbers are the first free ones of the placed parts, the links and the shelf's parts. */
inline std::vector<Example> belts(int place, int link, int step) {
    const auto inst = [&](int more) { return "\"inst-" + std::to_string(place + more) + "\""; };
    const auto shelf = [](const char *id, const std::string &more = {}) {
        return R"({"file":)" + json::write(json::Value{library::find_part(library::builtin_library(), id)->text}) + more + "}";
    };
    const auto insert = [&](const char *id, const std::string &at, const std::string &more = {}) {
        return Example{"insert_instance", R"({"library":)" + shelf(id, more) + R"(,"at":[)" + at + "]}"};
    };
    const auto rail = std::to_string(step);
    std::vector<Example> list;
    list.push_back(insert("v-slot-2040", "0,0,1,1,0,0,0,1,0,0,0,100", R"(,"size":"2040","settings":{"length":"600 mm"})"));
    list.push_back(insert("gt2-idler", "1,0,0,0,1,0,0,0,1,640,64,120"));
    list.push_back(insert("stepper-motor-nema-17", "1,0,0,0,1,0,0,0,1,-200,300,0"));
    list.push_back(insert("gt2-belt-clamp", "1,0,0,0,1,0,0,0,1,300,0,130"));
    list.push_back({"add_mate", R"({"type":"slider","still":{"place":)" + inst(0) + R"(,"on":"face","name":{"feature":"library_part-)" + rail + R"(","path":"library_part-)" + rail + R"(/face-4"}},"moving":{"place":)" + inst(3) + "}}"});
    list.push_back({"snap_motor", R"({"motor":)" + inst(2) + R"(,"rail":)" + inst(0) + R"(,"end":"start","side":"back","pulley":)" + shelf("gt2-pulley", R"(,"size":"20 teeth")") + "}"});
    list.push_back({"add_belt_drive", R"({"pulley":)" + inst(4) + R"(,"idlers":[)" + inst(1) + R"(],"clamp":)" + inst(3) + R"(,"steps":200,"microsteps":16})"});
    list.push_back({"edit_belt_drive", R"({"link":"link-)" + std::to_string(link) + R"(","closed":true,"stock":[1400,1450],"slot":100,"move_idler":true})"});
    return list;
}

} // namespace examples
