// The changes of the module cam in the random walk: after step 200, a job for a body, its name, a second setup, two operations and
// what can be done with them, and those that its shapes ask for, each once in the place of a new name, another printer, another stock,
// other units or another order of the parameters, which no later change of the walk needs.
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/commands.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/model.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>
#include <variant>

namespace walks {

/** A body of its own that can be built just now, or empty. */
inline std::string body_to_cut(const core::Model &model) {
    for (const auto &body : eval::plan_of(model).bodies)
        if (body.merged_into.empty() && core::cam::place(model, body.id, {}).problem.empty())
            return body.id;
    return {};
}

/** Whether the shapes of the body of a job ask for an operation in the setup that `args` names. */
inline bool has_shapes_to_cut(const core::Model &model, const std::string &args) {
    return !std::holds_alternative<core::Refusal>(core::builtin_commands().at("add_model_operations").apply(model, *json::parse(args)));
}

/** The change that gives a job a body whose shapes ask for an operation in the setup that `args` names, or empty. */
inline std::string job_with_shapes(const core::Model &model, const std::string &job, const std::string &args) {
    for (const auto &body : eval::plan_of(model).bodies) {
        if (!body.merged_into.empty())
            continue;
        auto change = R"({"job":")" + job + R"(","body":")" + body.id + R"("})";
        const auto after = core::builtin_commands().at("change_job").apply(model, *json::parse(change));
        if (const auto *applied = std::get_if<core::Applied>(&after); applied && has_shapes_to_cut(applied->model, args))
            return change;
    }
    return {};
}

inline Walk cam() {
    Walk walk{.module = "cam", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.waiting.emplace_back([done = std::make_shared<int>(0)](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto type = *json::parse(chosen)->member("type")->as<std::string>();
        // the printer that the walk of the module print sets after step 440 is needed there
        const bool is_spare = type == "rename_feature" || type == "rename_part" || (type == "set_printer" && step.number <= 440) || type == "arrange_parameters" ||
                              type == "set_units" || type == "set_stock";
        if (*done == 13 || step.number <= 200 || !step.types.count(type) || !is_spare)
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
            return made("change_setup", R"({"setup":")" + setups[1].id + R"(","name":"Underside","workholding":{"kind":"clamps","clamps":[{"x":0,"y":20,"width":20,"depth":20,"height":30}]}})");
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
        case 11: {
            if (setups.size() != 1)
                break;
            const auto args = R"({"setup":")" + setups[0].id + R"("})";
            if (has_shapes_to_cut(step.model, args))
                return made("add_model_operations", args);
            // Its body has nothing to cut any more: the job goes on with another one, and this turn comes again.
            if (const auto other = job_with_shapes(step.model, job.id, args); !other.empty())
                return commands::make("change_job", other);
            break;
        }
        default:
            return made("delete_job", R"({"job":")" + job.id + R"("})");
        }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
