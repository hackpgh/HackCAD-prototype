// The changes of the module splits in the random walk: after step 400, a block made a two-part enclosure, then a block split
// on the right plane, the split moved, a lip put on it and the lip given a wider clearance, each once in the place of a change
// of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk splits() {
    Walk walk{.module = "splits", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 5 || step.number <= 400 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                const auto made = [&](const std::string &type, const std::string &rest) { // an edit names only its feature
                    *done += 1;
                    return commands::make(type, (type.starts_with("edit") ? "{" : R"({"part":")" + part->id + R"(",)") + rest + "}");
                };
                if (*done == 2 && feature->type == "split")
                    return made("edit_split", R"("feature":")" + feature->id + R"(","offset":1)");
                if (*done == 3 && feature->type == "split")
                    return made("add_lip", R"("split":")" + feature->id + R"(","wall":2,"clearance":0.2)");
                if (*done == 4 && feature->type == "lip")
                    return made("edit_lip", R"("feature":")" + feature->id + R"(","clearance":0.3)");
                if (*done == 0 && feature->type == "extrude" && !feature->params.contains("sketch"))
                    return made("add_enclosure", R"("body":")" + feature->id + R"(","wall":2,"at":1,"clearance":0.2)");
                if (*done == 1 && feature->type == "extrude" && !feature->params.contains("sketch"))
                    return made("add_split", R"("body":")" + feature->id + R"(","plane":"right","offset":0)");
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
