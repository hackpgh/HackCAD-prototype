// The changes of the module drawing in the random walk: after step 300 a sheet of a part, a view of it moved and set, a cell of its
// title block typed over, and later a second sheet deleted, each in the place of a change of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk drawing() {
    Walk walk{.module = "drawing", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 6 || step.number <= 300 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (*done == 0 || *done == 4) {
            if (step.model.parts.empty())
                return std::nullopt;
            ++*done;
            return commands::make("add_sheet", R"({"parts":[")" + step.model.parts.front()->id +
                                                   R"("],"size":"A3","projection":"third","layout":"plain","scale":0.5,)"
                                                   R"("views":[{"kind":"front","x":120,"y":90},{"kind":"top","x":120,"y":200},)"
                                                   R"({"kind":"right","x":250,"y":90}],"date":"2026-12-22"})");
        }
        if (step.model.sheets.empty())
            return std::nullopt;
        const auto &sheet = step.model.sheets.front()->id;
        ++*done;
        if (*done == 2)
            return commands::make("move_view", R"({"sheet":")" + sheet + R"(","view":"front","x":130,"y":100})");
        if (*done == 3)
            return commands::make("set_view", R"({"sheet":")" + sheet + R"(","view":"right","hidden":false,"smooth":true})");
        if (*done == 4)
            return commands::make("set_title_cell", R"({"sheet":")" + sheet + R"(","cell":"material","text":"Oak"})");
        return commands::make("delete_sheet", R"({"sheet":")" + step.model.sheets.back()->id + R"("})");
    });
    return walk;
}

} // namespace walks
