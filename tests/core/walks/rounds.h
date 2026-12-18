// The changes of the module rounds in the random walk: after step 370, two vertical edges of the first block rounded, the
// radius changed, a top edge of it bevelled and the bevel changed, each once in the place of a change of a type the walk has
// made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk rounds() {
    Walk walk{.module = "rounds", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 4 || step.number <= 370 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                const auto edge = [&](const std::string &a, const std::string &b) {
                    return R"({"feature":")" + feature->id + R"(","path":")" + feature->id + "/" + a + "+" + feature->id + "/" + b + "\"}";
                };
                if (*done == 1 && feature->type == "fillet") {
                    *done = 2;
                    return commands::make("edit_fillet", R"({"feature":")" + feature->id + R"(","sizeA":0.2})");
                }
                if (*done == 3 && feature->type == "chamfer") {
                    *done = 4;
                    return commands::make("edit_chamfer", R"({"feature":")" + feature->id + R"(","type":"angle","angleA":40})");
                }
                if ((*done == 0 || *done == 2) && feature->type == "extrude" && !feature->params.contains("sketch")) {
                    const bool round = *done == 0;
                    *done += 1;
                    if (round)
                        return commands::make("add_fillet", R"({"part":")" + part->id + R"(","groups":[{"letter":"A","edges":[)" +
                                                                edge("line-1/side", "line-2/side") + "," + edge("line-3/side", "line-4/side") +
                                                                R"(]}],"sizeA":0.1})");
                    return commands::make("add_chamfer", R"({"part":")" + part->id + R"(","groups":[{"letter":"A","edges":[)" +
                                                             edge("line-1/side", "region(line-1,line-2,line-3,line-4)/end") +
                                                             R"(]}],"sizeA":0.1})");
                }
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
