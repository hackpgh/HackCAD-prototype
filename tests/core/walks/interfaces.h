// The module assembly (src/core/assembly/), interface sketches (R-SKT-045): two blocks, one on the other, and a pin with its hole between them.
#pragma once

#include "walk.h"

#include <cstddef>
#include <optional>
#include <string>

namespace walks {

/** A part of the walk of the module assembly. Nothing of it stays, so that the changes that chance makes meet what they did without it. */
inline std::optional<std::string> interfaces(const Step &step) {
    static constexpr std::size_t FIRST = 116;
    if (step.number < FIRST || step.number > FIRST + 13)
        return std::nullopt;
    const auto id = [](const auto &all, std::size_t back, const char *none) { return "\"" + (all.size() > back ? all[all.size() - 1 - back]->id : std::string(none)) + "\""; };
    const auto part = id(step.model.parts, 0, "part-0");
    const auto side = [&](std::size_t back, const char *which) {
        const bool there = step.model.parts.size() > back && !step.model.parts[step.model.parts.size() - 1 - back]->features.empty();
        const auto block = there ? step.model.parts[step.model.parts.size() - 1 - back]->features.front()->id : std::string("extrude-0");
        return R"({"place":)" + id(step.model.instances, back, "inst-0") + R"(,"on":"face","name":{"feature":")" + block + R"(","path":")" + block +
               "/region(line-1,line-2,line-3,line-4)/" + which + "\"}}";
    };
    std::string sketch = R"("sketch-0")", main = R"("interface-0")";
    for (const auto &one : step.model.parts)
        for (const auto &feature : one->features) {
            const auto attachment = feature->params.find("attachment");
            if (feature->type == "sketch" && attachment != feature->params.end() && attachment->second.member("joint"))
                sketch = "\"" + feature->id + "\"";
            if (feature->type == "interface")
                main = "\"" + feature->id + "\"";
        }
    switch (step.number - FIRST) {
    case 0:
        return commands::part("Lower half");
    case 1:
    case 4:
        return commands::make("add_extrude", R"({"part":)" + part + R"(,"width":60,"depth":40,"distance":20})");
    case 2:
        return commands::make("insert_instance", R"({"part":)" + part + R"(,"at":[1,0,0,0,1,0,0,0,1,0,900,0]})");
    case 3:
        return commands::part("Upper half");
    case 5:
        return commands::make("insert_instance", R"({"part":)" + part + R"(,"at":[1,0,0,0,1,0,0,0,1,0,900,20]})");
    case 6:
        return commands::make("add_mate", R"({"type":"fastened","still":)" + side(1, "end") + R"(,"moving":)" + side(0, "start") + "}");
    case 7:
        return commands::make("add_interface_sketch", R"({"mate":)" + id(step.model.mates, 0, "mate-0") + "}");
    case 8:
        return commands::make("draw_shape", R"({"feature":)" + sketch + R"(,"shape":"circle","points":[[0,0],[5,0]]})");
    case 9:
        return commands::make("add_interface", R"({"sketch":)" + sketch + R"(,"adds":"still","depth":6,"fit":"slip"})");
    case 10:
        return commands::make("edit_interface", R"({"feature":)" + main + R"(,"adds":"moving","gap":0.3})");
    case 11:
        return commands::make("delete_instances", R"({"instances":[)" + id(step.model.instances, 1, "inst-0") + "," + id(step.model.instances, 0, "inst-0") + "]}");
    default:
        return commands::make("delete_part", R"({"part":)" + part + "}");
    }
}

} // namespace walks
