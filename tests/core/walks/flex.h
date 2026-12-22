// The changes of the module flex in the random walk: after step 400, in a part with two extrusions, a snap fit between them, its
// number changed, a living hinge made thicker, a spring shown compressed and a diffuser round the top of the first made thicker, each once in the place of a change of a type the walk
// has made already. They need not build: the walk checks the document.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace walks {

inline Walk flex() {
    Walk walk{.module = "flex", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 8 || step.number <= 400 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        static const char *const ADDED[] = {"snap_fit", "living_hinge", "spring", "diffuser"};
        for (const auto &part : step.model.parts) {
            std::vector<std::string> blocks;
            for (const auto &feature : part->features) {
                if (feature->type == "extrude")
                    blocks.push_back(feature->id);
                if (*done % 2 == 1 && feature->type == ADDED[*done / 2]) { // an edit names only its feature
                    const char *const changes[] = {R"("number":3)", R"("thickness":0.6)", R"("shown":"compressed")", R"("thickness":1.5)"};
                    *done += 1;
                    return commands::make("edit_" + feature->type, R"({"feature":")" + feature->id + R"(",)" + changes[(*done - 1) / 2] + "}");
                }
            }
            if (*done % 2 == 1 || blocks.size() < 2)
                continue;
            const std::string bodies[] = {R"("hook":")" + blocks[1] + R"(","catch":")" + blocks[0] + "\"",
                                          R"("first":")" + blocks[0] + R"(","second":")" + blocks[1] + "\"",
                                          R"("moving":")" + blocks[1] + R"(","fixed":")" + blocks[0] + R"(","travel":5)",
                                          R"("edge":{"feature":")" + blocks[0] + R"(","path":")" + blocks[0] + "/line-1/side+" + blocks[0] +
                                              R"(/region(line-1,line-2,line-3,line-4)/end"})"};
            const auto type = std::string("add_") + ADDED[*done / 2];
            const auto args = R"({"part":")" + part->id + R"(",)" + bodies[*done / 2] + "}";
            *done += 1;
            return commands::make(type, args);
        }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
