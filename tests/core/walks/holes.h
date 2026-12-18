// The changes of the module holes in the random walk: after step 350, an M3 hole through the top of the first block, and then
// that hole made an M4 counterbore 2 mm deep, each once in the place of a change of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk holes() {
    Walk walk{.module = "holes", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 2 || step.number <= 350 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (*done == 1 && feature->type == "hole") {
                    *done = 2;
                    return commands::make("edit_hole", R"({"feature":")" + feature->id +
                                                           R"(","kind":"counterbore","size":"M4","through":false,"depth":2})");
                } else if (*done == 0 && feature->type == "extrude" && !feature->params.contains("sketch")) {
                    *done = 1;
                    return commands::make("add_hole", R"({"part":")" + part->id + R"(","kind":"simple","size":"M3","face":{"feature":")" +
                                                          feature->id + R"(","path":")" + feature->id +
                                                          R"(/region(line-1,line-2,line-3,line-4)/end"},"through":true,)"
                                                          R"("positions":[{"x":0.5,"y":0.5}]})");
                }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
