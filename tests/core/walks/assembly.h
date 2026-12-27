// The changes of the module assembly in the random walk: the rail of the module joints made too short, made to fit again, and an order
// for the parts, in turn, after the joints are made and before the other modules use the last steps.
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
    return walk;
}

} // namespace walks
