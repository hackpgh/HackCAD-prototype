// The changes of the module board_milling in the random walk: late in it, once, a board from its files and a job for it, each in the
// place of a change that no later one needs.
#pragma once

#include "core/cam/board_update.h"
#include "core/cam/project_board.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include "../examples/board_milling.h"
#include "walk.h"

#include <optional>
#include <string>

namespace walks {

inline Walk board_milling() {
    Walk walk{.module = "board_milling", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (step.types.count("add_board_job") || step.number <= 422 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (!step.types.count("import_board"))
            return commands::make("import_board", examples::small_board() + "}");
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (feature->type == "milled_board")
                    return commands::make("add_board_job", R"({"machine":{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL"},"body":")" + feature->id + R"("})");
        return std::nullopt; // undone
    });
    // A board of the project, as soon as it can be milled, and its job again after a change of the board (R-ELEC-016).
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto made = step.types.count("mill_board");
        if (step.number <= 320 || !step.types.count("place_on_board") || step.types.count("update_board_job") || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &layout : step.model.layouts) {
            const auto body = core::cam::body_of_layout(step.model, layout->id);
            if (made || body.empty())
                continue;
            const auto found = core::cam::hindrance_of(step.model, *layout);
            if (found.problem.empty() && found.errors == 0)
                return commands::make("mill_board", R"({"layout":")" + layout->id + R"(","openConnections":true,"job":{"machine":{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL"}}})");
        }
        for (const auto &job : step.model.jobs)
            if (core::cam::board_state(step.model, *job) == core::cam::BoardState::out_of_date) {
                const auto *layout = core::cam::layout_of_body(step.model, job->body);
                const auto found = core::cam::hindrance_of(step.model, *layout);
                if (found.problem.empty() && found.errors == 0)
                    return commands::make("update_board_job", R"({"job":")" + job->id + R"(","openConnections":true,"again":true})");
            } else if (made && core::cam::board_state(step.model, *job) == core::cam::BoardState::current) { // nothing else has changed its board
                return commands::make("set_board", R"({"layout":")" + core::cam::layout_of_body(step.model, job->body)->id + R"(","thickness":1.2})");
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
