// The changes of the module variants in the random walk: a parameter of the project ticked as a column, rows added, changed, moved,
// used and deleted, and the column unticked again, in turn, near the end, where they change no step that another module counts on.
#pragma once

#include "core/params/variants.h"

#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <variant>

namespace walks {

inline Walk variants() {
    Walk walk{.module = "variants", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    auto turn = std::make_shared<std::size_t>(0);
    walk.scheduled.emplace_back([turn](const Step &step) -> std::optional<std::string> {
        static constexpr std::array<std::size_t, 16> STEPS = {452, 454, 456, 459, 462, 464, 466, 469, 477, 479, 481, 484, 486, 488, 491, 493};
        if (std::find(STEPS.begin(), STEPS.end(), step.number) == STEPS.end())
            return std::nullopt;
        const auto &model = step.model;
        const auto table = core::params::table_of(model);
        const auto valued = [&model](const std::string &id) {
            for (const auto &parameter : model.parameters)
                if (parameter->id == id)
                    return std::holds_alternative<core::params::Quantity>(parameter->value);
            return false;
        };
        std::optional<std::string> command;
        const auto row = [&](std::size_t i) { return R"({"variant":")" + table.rows[i].id + "\""; };
        switch (*turn % 8) {
        case 0:
            for (const auto &parameter : model.parameters)
                if (!command && parameter->scope == "document" && parameter->kind == core::params::Kind::length && valued(parameter->id))
                    command = commands::make("vary_parameter", R"({"parameter":")" + parameter->id + R"(","vary":true})");
            break;
        case 1:
        case 2: {
            bool all = !table.columns.empty();
            for (const auto &column : table.columns)
                all = all && valued(column);
            if (all)
                command = commands::make("add_variant", R"({"name":"v)" + std::to_string(step.number) + R"(","quantity":2})");
            break;
        }
        case 3:
            if (!table.rows.empty())
                command = commands::make("change_variant", row(0) + R"(,"name":"w)" + std::to_string(step.number) + "\"}");
            break;
        case 4:
            if (!table.rows.empty())
                command = commands::make("move_variant", row(table.rows.size() - 1) + R"(,"to":0})");
            break;
        case 5:
            if (!table.rows.empty() && !core::params::variant_problem(model, table, table.rows.front()))
                command = commands::make("use_variant", row(0) + "}");
            break;
        case 6:
            if (!table.rows.empty())
                command = commands::make("delete_variant", row(0) + "}");
            break;
        default:
            if (!table.columns.empty())
                command = commands::make("vary_parameter", R"({"parameter":")" + table.columns.front() + R"(","vary":false})");
        }
        *turn += command ? 1 : 0;
        return command;
    });
    return walk;
}

} // namespace walks
