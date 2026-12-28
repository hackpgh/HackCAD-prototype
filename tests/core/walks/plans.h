// The change of the module plans in the random walk: another choice for the printed plans, once, in the place of a command of a type
// that came before.
#pragma once

#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk plans() {
    Walk walk{.module = "plans", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.waiting.emplace_back([done = std::make_shared<bool>(false)](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done || step.number <= 300 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        *done = true;
        return commands::make("set_plan_set", R"({"paper":"Tabloid","leftOut":["exploded"]})");
    });
    return walk;
}

} // namespace walks
