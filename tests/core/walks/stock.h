// The changes of the module stock in the random walk: a rough board for the project and what is drawn next, milled, a rail cut from it, given another width,
// and taken away again, then a length of tube, in turn, near the end, where they change no step that another module counts on.
#pragma once

#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline Walk stock() {
    Walk walk{.module = "stock", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::array<std::size_t, 12> STEPS = {451, 453, 455, 457, 458, 459, 460, 461, 462, 464, 466, 495};
        const auto at = std::find(STEPS.begin(), STEPS.end(), step.number);
        if (at == STEPS.end())
            return std::nullopt;
        switch (at - STEPS.begin()) {
        case 0:
            return commands::make("use_stock", R"({"stock":{"id":"walked","name":"Oak 8/4","values":{"thickness":50.8,"width":152.4,"length":2438.4},)"
                                               R"("actual":{"thickness":50.8,"width":152.4,"length":2438.4},"form":"rough"},"project":true,"laid":true})");
        case 1:
            return commands::make("change_stock", R"({"id":"walked","milled":{"kind":"thickness","formula":"40 mm"}})");
        case 2:
            return commands::make("add_stock_cut", R"({"length":508,"width":38,"name":"Rail"})");
        case 3:
            return commands::make("change_stock", R"({"id":"walked","actual":{"width":160}})");
        case 4:
            return commands::make("edit_stock_cut", R"({"feature":"stock_cut-1","width":32,"grain":"length"})");
        case 5:
            return commands::make("add_glue_up", R"({"length":600,"width":400,"at":[0,3000]})");
        case 6:
            return commands::make("edit_glue_up", R"({"feature":"glue_up-1","width":300,"moved":[10]})");
        case 7:
            return commands::make("change_stock", R"({"id":"walked","reset":true,"milled":{"kind":"none"}})");
        case 8:
            return commands::make("use_stock", R"({"project":true,"laid":true})");
        case 9:
            return commands::make("add_stock_bar", R"({"stock":{"id":"walked-tube","name":"Tube 30 × 2 mm","values":{"thickness":30,"width":30,"wall":2},)"
                                                   R"("actual":{"thickness":30,"width":30,"wall":2},"form":"square_tube"},"length":300,"at":[0,4000]})");
        case 10:
            return commands::make("edit_stock_bar", R"({"feature":"stock_bar-1","length":200})");
        default:
            return commands::make("set_cut_list", R"({"waste":25,"kerf":3})");
        }
    });
    return walk;
}

} // namespace walks
