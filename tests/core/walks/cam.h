// The changes of the module cam in the random walk: after step 200, a job for a body, its name, a second setup, two operations and
// what can be done with them, each once in the place of a new name, another printer, other units or another order of the parameters,
// which no later change of the walk needs.
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/model.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

/** A body of its own that can be built just now, or empty. */
inline std::string body_to_cut(const core::Model &model) {
    for (const auto &body : eval::plan_of(model).bodies)
        if (body.merged_into.empty() && core::cam::place(model, body.id, {}).problem.empty())
            return body.id;
    return {};
}

inline Walk cam() {
    Walk walk{.module = "cam", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.waiting.emplace_back([done = std::make_shared<int>(0)](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto type = *json::parse(chosen)->member("type")->as<std::string>();
        // the printer that the walk of the module print sets after step 440 is needed there
        const bool is_spare = type == "rename_feature" || type == "rename_part" || (type == "set_printer" && step.number <= 440) || type == "arrange_parameters" ||
                              type == "set_units";
        if (*done == 12 || step.number <= 200 || !step.types.count(type) || !is_spare)
            return std::nullopt;
        const auto made = [&](const char *type, const std::string &args) {
            *done += 1;
            return commands::make(type, args);
        };
        if (*done == 0) {
            const auto body = body_to_cut(step.model);
            if (body.empty())
                return std::nullopt;
            return made("add_job", R"({"machine":{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL"},"body":")" + body + R"("})");
        }
        if (step.model.jobs.empty()) // undone
            return std::nullopt;
        const auto &job = *step.model.jobs.front();
        const auto &setups = job.setups;
        const auto needs = [&](std::size_t operations) { return setups.size() == 2 && setups[0].operations.size() == operations; };
        switch (*done) {
        case 1:
            return made("change_job", R"({"job":")" + job.id + R"(","name":"Lid"})");
        case 2:
            return made("add_setup", R"({"job":")" + job.id + R"(","flip":"x"})");
        case 3:
            if (!needs(0))
                break;
            return made("change_setup", R"({"setup":")" + setups[1].id + R"(","name":"Underside"})");
        case 4:
        case 5:
            if (!needs(static_cast<std::size_t>(*done) - 4))
                break;
            return made("add_operation", R"({"setup":")" + setups[0].id + R"(","type":"drill","tool":"bit-)" + std::to_string(*done) + R"(","settings":{"depth":3}})");
        case 6:
            if (!needs(2))
                break;
            return made("change_operation", R"({"operation":")" + setups[0].operations[0].id + R"(","tool":"bit-6","settings":{"depth":4}})");
        case 7:
            if (!needs(2))
                break;
            return made("move_operation", R"({"operation":")" + setups[0].operations[0].id + R"(","to":0,"setup":")" + setups[1].id + R"("})");
        case 8:
            if (!needs(1))
                break;
            return made("delete_operation", R"({"operation":")" + setups[0].operations[0].id + R"("})");
        case 9:
            if (!needs(0) || job.tools.empty() || job.tools.front().number == 1)
                break;
            return made("renumber_tools", R"({"job":")" + job.id + R"("})");
        case 10:
            if (!needs(0))
                break;
            return made("delete_setup", R"({"setup":")" + setups[1].id + R"("})");
        default:
            return made("delete_job", R"({"job":")" + job.id + R"("})");
        }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
