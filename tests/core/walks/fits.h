// The changes of the module fits in the random walk: after step 420, a socket in the top of a block for the block itself, made
// deeper, five test pieces of its slip fit, the gap that fitted kept and a machine chosen, each once in the place of a change
// of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk fits() {
    Walk walk{.module = "fits", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 5 || step.number <= 420 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (*done == 3) {
            *done += 1;
            return commands::make("save_fit", R"({"fit":"slip","gap":0.25,"date":"2026-12-20","scope":"printer"})");
        }
        if (*done == 4) {
            *done += 1;
            return commands::make("set_machine", R"({"machine":{"id":"router","name":"Router","values":{"slip":0.05,"tool":3.175}}})");
        }
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                if (*done == 1 && feature->type == "socket") {
                    *done += 1;
                    return commands::make("edit_socket", R"({"feature":")" + feature->id + R"(","depth":2})");
                }
                if (feature->type != "extrude" || feature->params.contains("sketch"))
                    continue;
                if (*done == 0) {
                    *done += 1;
                    return commands::make("add_socket", R"({"part":")" + part->id + R"(","face":{"feature":")" + feature->id + R"(","path":")" +
                                                            feature->id + R"(/region(line-1,line-2,line-3,line-4)/end"},"holds":")" +
                                                            feature->id + R"(","fit":"slip","depth":1})");
                }
                if (*done == 2) {
                    *done += 1;
                    return commands::make("add_fit_test", R"({"holds":")" + feature->id + R"(","fit":"slip","part":")" + part->id + R"("})");
                }
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
