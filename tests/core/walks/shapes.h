// The changes of the module shapes in the random walk: after step 250, a revolve, a sweep and a loft of the first sketch that has
// line-1, each changed once, in the place of a change of a type the walk has made already, as in the walk of extrude. The changes
// after them differ: started after step 300 or 450, the walk left out drag_sketch or lock_position.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk shapes() {
    Walk walk{.module = "shapes", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 6 || step.number <= 250 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                const auto own = [&](const char *kind) { return feature->type == kind; };
                const auto id = R"({"feature":")" + feature->id + "\"";
                if (*done == 0 && own("sketch") && json::write(feature->params.at("entities")).find("\"line-1\"") != std::string::npos) {
                    const auto sketch = R"("sketch":")" + feature->id + "\"";
                    const auto in = R"({"part":")" + part->id + "\",";
                    ++*done;
                    return commands::make("add_revolve", in + sketch + R"(,"regions":["line-1"],"axis":"x","angle":90})");
                }
                if (*done == 1 && own("revolve")) {
                    ++*done;
                    return commands::make("edit_revolve", id + R"(,"angle":360})");
                }
                if (*done == 2 && own("revolve")) {
                    const auto sketch = *feature->params.at("sketch").as<std::string>();
                    ++*done;
                    return commands::make("add_sweep", R"({"part":")" + part->id + R"(","diameter":2,"path":{"sketch":")" + sketch +
                                                           R"(","curves":["line-1"]}})");
                }
                if (*done == 3 && own("sweep")) {
                    ++*done;
                    return commands::make("edit_sweep", id + R"(,"upright":true})");
                }
                if (*done == 4 && own("sweep")) {
                    const auto sketch = *feature->params.at("path").member("sketch")->as<std::string>();
                    const auto profile = R"({"sketch":")" + sketch + R"(","region":"line-1"})";
                    ++*done;
                    return commands::make("add_loft", R"({"part":")" + part->id + R"(","profiles":[)" + profile + "," + profile + "]}");
                }
                if (*done == 5 && own("loft")) {
                    ++*done;
                    return commands::make("edit_loft", id + R"(,"operation":"new_body"})");
                }
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
