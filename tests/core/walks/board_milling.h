// The changes of the module board_milling in the random walk: late in it, once, a board from its files and a job for it, each in the
// place of a change that no later one needs.
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include "../examples/board_milling.h"
#include "walk.h"

#include <optional>
#include <string>

namespace walks {

inline Walk board_milling() {
    Walk walk{.module = "board_milling", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (step.types.count("add_board_job") || step.number <= 422 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (!step.types.count("import_board"))
            return commands::make("import_board", examples::small_board() + "}");
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (feature->type == "milled_board")
                    return commands::make("add_board_job", R"({"machine":{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL"},"body":")" + feature->id + R"("})");
        return std::nullopt; // undone
    });
    return walk;
}

} // namespace walks
