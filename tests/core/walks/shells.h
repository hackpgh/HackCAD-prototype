// The changes of the module shells in the random walk: after step 380, two sides of a block leaned by a draft and the draft
// turned, then the block hollowed and its wall changed, each once in the place of a change of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk shells() {
    Walk walk{.module = "shells", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 4 || step.number <= 380 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                const auto face = [&](const std::string &path) {
                    return R"({"feature":")" + feature->id + R"(","path":")" + feature->id + "/" + path + "\"}";
                };
                if (*done == 1 && feature->type == "draft") {
                    *done = 2;
                    return commands::make("edit_draft", R"({"feature":")" + feature->id + R"(","flip":true})");
                }
                if (*done == 3 && feature->type == "shell") {
                    *done = 4;
                    return commands::make("edit_shell", R"({"feature":")" + feature->id + R"(","wall":0.3})");
                }
                if ((*done == 0 || *done == 2) && feature->type == "extrude" && !feature->params.contains("sketch")) {
                    const bool lean = *done == 0;
                    *done += 1;
                    if (lean)
                        return commands::make("add_draft", R"({"part":")" + part->id + R"(","faces":[)" + face("line-1/side") +
                                                               R"(],"pull":)" + face("region(line-1,line-2,line-3,line-4)/start") +
                                                               R"(,"angle":1})");
                    return commands::make("add_shell", R"({"part":")" + part->id + R"(","body":")" + feature->id + R"(","faces":[)" +
                                                           face("region(line-1,line-2,line-3,line-4)/end") + R"(],"wall":0.2})");
                }
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
