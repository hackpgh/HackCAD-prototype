// The changes of the module extrude in the random walk: new blocks, a new distance for one, and a face of a block pushed or pulled,
// pulled again, and opened again.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk extrude() {
    Walk walk{.module = "extrude", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto add = [](const Step &step, const Part &part) -> std::optional<std::string> {
        return commands::extrude(part.part.id, 1 + 0.1 * static_cast<double>(step.below(1000)), 7, 3);
    };
    walk.places = {{.place = 2, .part = add, .feature = {}}, {.place = 3, .part = add, .feature = {}}};
    walk.own["extrude"] = [](const Step &step, const Part &, const core::Feature &feature) -> std::optional<std::string> {
        return commands::distance(feature.id, 1 + 0.001 * static_cast<double>(step.below(100000)));
    };
    walk.own["push_pull"] = [](const Step &step, const Part &, const core::Feature &feature) -> std::optional<std::string> {
        return commands::make("edit_push_pull", R"({"feature":")" + feature.id + R"(","distance":)" +
                                                    std::to_string(0.5 + 0.001 * static_cast<double>(step.below(1000))) + "}");
    };
    // After step 200, the top of the first block is pulled, the pull changed, and then given its settings again as its panel does, each once in the place of a command of a
    // type that came before; as in the walk of attach, this leaves the random draws of the walk as they were.
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 3 || step.number <= 200 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (*done == 2 && feature->type == "push_pull") { // opened again in its panel (R-HIST-013)
                    *done = 3;
                    return commands::make("replace_step", R"({"feature":")" + feature->id + R"(","type":"push_pull","settings":{"faces":)" +
                                                              json::write(feature->params.at("faces")) +
                                                              R"(,"distance":4}})");
                } else if (*done == 1 && feature->type == "push_pull") {
                    *done = 2;
                    return commands::make("edit_push_pull", R"({"feature":")" + feature->id + R"(","distance":3})");
                } else if (*done == 0 && feature->type == "extrude" && !feature->params.contains("sketch")) {
                    *done = 1;
                    return commands::make("add_push_pull", R"({"faces":[{"feature":")" + feature->id + R"(","path":")" + feature->id +
                                                               R"(/region(line-1,line-2,line-3,line-4)/end"}],"distance":2})");
                }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
