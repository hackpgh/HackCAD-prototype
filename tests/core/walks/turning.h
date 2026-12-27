// The changes of the module turning in the random walk: the piece of the module stock made square, its profile in one arc, turned, and then square at the top, in turn,
// between the steps that other modules take.
#pragma once

#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline Walk turning() {
    Walk walk{.module = "turning", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::array<std::size_t, 5> STEPS = {478, 480, 482, 490, 492};
        const auto at = std::find(STEPS.begin(), STEPS.end(), step.number);
        if (at == STEPS.end())
            return std::nullopt;
        std::string sketch, turned; // the last of each
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                if (feature->type == "sketch" && feature->params.contains("attachment") && feature->params.at("attachment").member("blank"))
                    sketch = feature->id;
                if (feature->type == "turning")
                    turned = feature->id;
            }
        switch (at - STEPS.begin()) {
        case 0:
            return commands::make("edit_stock_cut", R"({"feature":"stock_cut-1","width":50.8})");
        case 1:
            return commands::make("start_turning", R"({"face":{"feature":"stock_cut-1","path":"stock_cut-1/region(line-1,line-2,line-3,line-4)/end"}})");
        case 2:
            return commands::make("draw_shape", R"({"feature":")" + sketch + R"(","shape":"arc","points":[[0,0],[15,-150],[0,-508]],"reach":0.01})");
        case 3:
            return commands::make("add_turning", R"({"sketch":")" + sketch + R"("})");
        default:
            return commands::make("edit_turning", R"({"feature":")" + turned + R"(","square":60})");
        }
    });
    return walk;
}

} // namespace walks
