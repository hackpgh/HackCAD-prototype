// The module assembly (src/core/assembly/), belts: a rail with an idler, a motor snapped to its end with a pulley, and a belt between them.
#pragma once

#include "walk.h"

#include "core/assembly/rail_end.h"
#include "core/json.h"
#include "core/library/part.h"

namespace walks {

/** A part of the walk of the module assembly. */
inline std::optional<std::string> belts(const Step &step) {
    static constexpr std::size_t FIRST = 356;
    if (step.number < FIRST || step.number > FIRST + 9)
        return std::nullopt;
    const auto id = [](const auto &all, std::size_t back, const char *none) { return "\"" + (all.size() > back ? all[all.size() - 1 - back]->id : std::string(none)) + "\""; };
    const auto place = [&](std::size_t back) { return id(step.model.instances, back, "inst-0"); };
    const auto file = [](const char *part) { return R"({"file":)" + json::write(json::Value{library::find_part(library::builtin_library(), part)->text}) + "}"; };
    const auto insert = [&](const char *part, const std::string &at) { return commands::make("insert_instance", R"({"library":)" + file(part) + R"(,"at":[)" + at + "]}"); };
    switch (step.number - FIRST) {
    case 0:
        return insert("v-slot-2040", "0,0,1,1,0,0,0,1,0,0,0,900");
    case 1:
        return insert("gt2-idler", "1,0,0,0,1,0,0,0,1,640,64,920");
    case 2:
        return insert("stepper-motor-nema-17", "1,0,0,0,1,0,0,0,1,-200,300,900");
    case 3:
        return insert("gt2-belt-clamp", "1,0,0,0,1,0,0,0,1,300,64,930");
    case 4: { // what the belt pulls: it slides straight out of the end of the rail
        if (step.model.instances.size() < 4)
            return std::nullopt;
        const auto rail = step.model.instances[step.model.instances.size() - 4]->id;
        const auto ends = assembly::rail_ends(step.model, "", rail);
        const auto face = ends.empty() ? std::nullopt : assembly::end_face(step.model, core::attach::bodies_of(step.model), "", rail, ends.front());
        if (!face)
            return std::nullopt;
        const json::Value name{json::Object{{"feature", {face->name.feature}}, {"path", {face->name.path}}}};
        return commands::make("add_mate", R"({"type":"slider","still":{"place":")" + rail + R"(","on":"face","name":)" + json::write(name) + R"(},"moving":{"place":)" + place(0) + "}}");
    }
    case 5:
        return commands::make("snap_motor", R"({"motor":)" + place(1) + R"(,"rail":)" + place(3) + R"(,"end":"start","pulley":)" + file("gt2-pulley") + "}");
    case 6:
        return commands::make("add_belt_drive", R"({"pulley":)" + place(0) + R"(,"idlers":[)" + place(3) + R"(],"clamp":)" + place(1) + R"(,"closed":true,"stock":[1400,1450],"slot":100})");
    case 7:
        return commands::make("edit_belt_drive", R"({"link":)" + id(step.model.links, 0, "link-0") + R"(,"move_idler":true})");
    case 8:
        return commands::make("delete_links", R"({"links":[)" + id(step.model.links, 0, "link-0") + "]}");
    default:
        return commands::make("delete_instances", R"({"instances":[)" + place(0) + "," + place(1) + "," + place(2) + "," + place(3) + "," + place(4) + "]}");
    }
}

} // namespace walks
