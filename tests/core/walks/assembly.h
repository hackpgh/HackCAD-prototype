// The changes of the module assembly in the random walk: the rail of the module joints made too short, made to fit again, and an order
// for the parts, in turn, after the joints are made and before the other modules use the last steps. Before them
// a part placed twice, grouped, taken apart and out again, one place left.
#pragma once

#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline Walk assembly() {
    Walk walk{.module = "assembly", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::array<std::size_t, 3> STEPS = {474, 475, 476};
        const auto at = std::find(STEPS.begin(), STEPS.end(), step.number);
        if (at == STEPS.end())
            return std::nullopt;
        const auto found = std::ranges::find_if(step.model.parts, [](const auto &one) { return one->name == "Joined"; });
        if (found == step.model.parts.end())
            return std::nullopt;
        std::string rail, joint;
        for (const auto &feature : (*found)->features) {
            if (feature->type == "extrude" && rail.empty())
                rail = feature->id;
            if (feature->type == "joint")
                joint = feature->id;
        }
        switch (at - STEPS.begin()) {
        case 0:
            return commands::make("edit_extrude", R"({"feature":")" + rail + R"(","width":38})");
        case 1:
            return commands::make("fix_fit", R"({"joint":")" + joint + R"("})");
        default:
            return commands::make("set_build_order", R"({"bodies":[")" + rail + R"("]})");
        }
    });
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::size_t FIRST = 172;
        if (step.number < FIRST || step.number > FIRST + 14 || step.number % 2 != 0 || step.model.parts.empty())
            return std::nullopt;
        const auto id = [&](std::size_t back) {
            const auto &all = step.model.instances;
            return all.size() > back ? "\"" + all[all.size() - 1 - back]->id + "\"" : std::string(R"("inst-0")");
        };
        switch ((step.number - FIRST) / 2) {
        case 0:
        case 1:
            return commands::make("insert_instance", R"({"part":")" + step.model.parts.back()->id + R"(","at":[1,0,0,0,1,0,0,0,1,300,0,0]})");
        case 2:
            return commands::make("create_assembly", R"({"name":"Group","instances":[)" + id(0) + "," + id(1) + "]}");
        case 3:
            return commands::make("set_instance", R"({"instance":)" + id(0) + R"(,"name":"Gantry"})");
        case 4:
            return commands::make("move_instances", R"({"instances":[)" + id(0) + R"(],"by":[0,1,0,-1,0,0,0,0,1,0,50,0]})");
        case 5:
            return commands::make("regroup_instances", R"({"instances":[)" + id(1) + R"(],"from":)" + id(0) + "}");
        case 6:
            return commands::make("dissolve_assembly", R"({"instance":)" + id(0) + "}");
        default:
            return commands::make("delete_instances", R"({"instances":[)" + id(0) + "]}");
        }
    });
    return walk;
}

} // namespace walks
