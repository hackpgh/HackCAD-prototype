// The changes of the module edge_profiles in the random walk: after step 410, a small square profile drawn on the front plane,
// cut round a top edge of the first block, then made to join upside down, each once in the place of a change of a type the walk
// has made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk edge_profiles() {
    Walk walk{.module = "edge_profiles", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 3 || step.number <= 410 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        const auto is_profile = [](const auto &feature) { return feature->type == "sketch" && json::write(json::Value{feature->params}).find("\"profile-4\"") != std::string::npos; };
        // A module after this one may have taken the step of the sketch: then it is drawn again.
        if (*done == 1 && std::ranges::none_of(step.model.parts, [&](const auto &part) { return std::ranges::any_of(part->features, is_profile); }))
            *done = 0;
        for (const auto &part : step.model.parts) {
            if (*done == 0) {
                *done = 1;
                return commands::make("add_sketch", R"({"part":")" + part->id + R"(","attachment":{"plane":"front","offset":0},"entities":[)"
                                      R"({"id":"profile-1","kind":"line","start":[0,0],"end":[0.5,0]},)"
                                      R"({"id":"profile-2","kind":"line","start":[0.5,0],"end":[0.5,0.5]},)"
                                      R"({"id":"profile-3","kind":"line","start":[0.5,0.5],"end":[0,0.5]},)"
                                      R"({"id":"profile-4","kind":"line","start":[0,0.5],"end":[0,0]}],"constraints":[]})");
            }
            std::string drawn, block;
            for (const auto &feature : part->features) {
                if (is_profile(feature))
                    drawn = feature->id;
                if (block.empty() && feature->type == "extrude" && !feature->params.contains("sketch"))
                    block = feature->id;
                if (*done == 2 && feature->type == "edge_profile") {
                    *done = 3;
                    return commands::make("edit_edge_profile", R"({"feature":")" + feature->id + R"(","operation":"join","upsideDown":true})");
                }
            }
            if (*done == 1 && !drawn.empty() && !block.empty()) {
                *done = 2;
                return commands::make("add_edge_profile", R"({"part":")" + part->id + R"(","sketch":")" + drawn + R"(","edges":[{"feature":")" +
                                                              block + R"(","path":")" + block + "/line-1/side+" + block +
                                                              R"(/region(line-1,line-2,line-3,line-4)/end"}],"operation":"cut"})");
            }
        }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
