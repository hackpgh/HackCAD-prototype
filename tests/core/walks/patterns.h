// The changes of the module patterns in the random walk: after step 390, the body of a block repeated and the count changed,
// mirrored and the plane changed, joined with its mirror and then intersected, and the mirror made an idler end and changed, each
// once in the place of a change of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk patterns() {
    Walk walk{.module = "patterns", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 8 || step.number <= 390 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                const auto &id = feature->id;
                const auto in_part = R"({"part":")" + part->id + "\",";
                const bool block = feature->type == "extrude" && !feature->params.contains("sketch");
                if (*done == 0 && block) {
                    *done = 1;
                    return commands::make("add_pattern", in_part + R"("body":")" + id +
                                                             R"(","kind":"linear","direction1":[1,0,0],"count1":2,"spacing1":0.5})");
                }
                if (*done == 1 && feature->type == "pattern") {
                    *done = 2;
                    return commands::make("edit_pattern", R"({"feature":")" + id + R"(","count1":3})");
                }
                if (*done == 2 && block) {
                    *done = 3;
                    return commands::make("add_mirror", in_part + R"("body":")" + id + R"(","plane":{"plane":"right","offset":0}})");
                }
                if (*done == 3 && feature->type == "mirror") {
                    *done = 4;
                    return commands::make("edit_mirror", R"({"feature":")" + id + R"(","plane":{"plane":"front","offset":1}})");
                }
                const auto named = feature->params.find("body");
                const auto *body = feature->type == "mirror" && named != feature->params.end() ? named->second.as<std::string>() : nullptr;
                if (*done == 4 && body) {
                    *done = 5;
                    return commands::make("add_combine", in_part + R"("body":")" + *body + R"(","others":[")" + id + R"("],"keep":true})");
                }
                if (*done == 5 && feature->type == "combine") {
                    *done = 6;
                    return commands::make("edit_combine", R"({"feature":")" + id + R"(","operation":"intersect"})");
                }
                if (*done == 6 && feature->type == "mirror") {
                    *done = 7;
                    return commands::make("add_idler_end", in_part + R"("mirror":")" + id + "\"}");
                }
                if (*done == 7 && feature->type == "idler_end") {
                    *done = 8;
                    return commands::make("edit_idler_end", R"({"feature":")" + id + R"(","length":12})");
                }
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
