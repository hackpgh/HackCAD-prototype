// The changes of the module print in the random walk: after step 440, the filament of slot 2 chosen, a block put on that slot and
// printed twice, each once in the place of a change of a type the walk has made already.
#pragma once

#include "core/eval/plan.h"
#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

/** A body that is a block of its own, such as set_slot takes; empty when there is none. */
inline std::string block_body(const core::Model &model) {
    for (const auto &body : eval::plan_of(model).bodies) {
        if (!body.merged_into.empty())
            continue;
        for (const auto &part : model.parts)
            for (const auto &feature : part->features)
                if (feature->id == body.id && feature->type == "extrude" && !feature->params.contains("sketch"))
                    return body.id;
    }
    return {};
}

inline Walk print() {
    Walk walk{.module = "print", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 3 || step.number <= 440 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (*done == 0) {
            *done += 1;
            return commands::make("set_filament", R"({"slot":2,"material":"PETG","colour":"#1F6FD6"})");
        }
        const auto body = block_body(step.model);
        if (body.empty())
            return std::nullopt;
        *done += 1;
        if (*done == 2)
            return commands::make("set_slot", R"({"body":")" + body + R"(","slot":2})");
        return commands::make("set_quantity", R"({"body":")" + body + R"(","quantity":2})");
    });
    return walk;
}

} // namespace walks
