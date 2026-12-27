// The changes of the module cabinets in the random walk: a sheet for what is drawn next, a cabinet from it, drawers in it, and changes of
// each, in turn, at the end, where they change no step that another module counts on.
#pragma once

#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline Walk cabinets() {
    Walk walk{.module = "cabinets", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::array<std::size_t, 6> STEPS = {479, 481, 483, 485, 487, 489};
        const auto at = std::find(STEPS.begin(), STEPS.end(), step.number);
        if (at == STEPS.end())
            return std::nullopt;
        switch (at - STEPS.begin()) {
        case 0:
            return commands::make("use_stock", R"({"stock":{"id":"walked-sheet","name":"Plywood 18 mm","values":{"thickness":18,"width":1220,"length":2440},)"
                                               R"("form":"sheet"},"next":true})");
        case 1:
            return commands::make("add_cabinet", R"({"width":500,"depth":610,"height":700,"at":[2000,0,0]})");
        case 2:
            return commands::make("add_drawers", R"({"cabinet":"cabinet-1","count":1,"heights":"even","fronts":"overlay"})");
        case 3:
            return commands::make("edit_drawers", R"({"feature":"drawers-1","fronts":"inset"})");
        case 4:
            return commands::make("edit_cabinet", R"({"feature":"cabinet-1","height":720})");
        default:
            return commands::make("edit_panel", R"({"feature":"cabinet-1","offset":5})");
        }
    });
    return walk;
}

} // namespace walks
