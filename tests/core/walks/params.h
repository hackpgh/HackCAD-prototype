// The changes of the module params in the random walk: parameters of the document, sizes that use them, groups, and the stock and the
// printer whose values they can read.
#pragma once

#include "core/params/parameters.h"

#include "walk.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace walks {

inline Walk params() {
    Walk walk{.module = "params", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.document.emplace_back([](const Step &step) -> std::optional<std::string> {
        const auto &model = step.model;
        const auto &below = step.below;
        auto all = model.parameters;
        std::erase_if(all, [](const auto &parameter) { // the yes/no parameters are for the conditions of the schedule below
            return parameter->scope != "document" || parameter->kind == core::params::Kind::yes_no;
        });
        const auto name = "p" + std::to_string(step.number);
        const auto which = all.empty() ? "" : R"({"parameter":")" + all[below(all.size())]->id + "\"";
        switch (all.empty() ? 0 : below(7)) {
        case 0:
            return commands::make("add_parameter", R"({"name":")" + name + R"(","formula":")" +
                                                       (all.empty() ? "" : all.front()->name + " + ") + "3 mm\"}");
        case 1: return commands::make("edit_parameter", which + R"(,"formula":")" + std::to_string(1 + below(50)) + " mm\"}");
        case 2: return commands::make("rename_parameter", which + R"(,"name":")" + name + "\"}");
        case 3: return commands::make("delete_parameter", which + R"(,"replacement":{"value":"now"}})");
        case 4:
            return commands::make("paste_parameters", R"({"text":"{\"hackcadParameters\":1,\"name\":\"S\",\"needs\":[],\"parameters\":[{)"
                                                      R"(\"name\":\")" + name + R"(\",\"formula\":\"4 mm\",\"kind\":\"length\",\"typed\":\"mm\"}]}"})");
        case 5:
            if (!model.parts.empty() && core::params::uses(model, all.back()->id).empty())
                return commands::make("move_parameter", R"({"parameter":")" + all.back()->id + R"(","part":")" + model.parts.back()->id + "\"}");
            return std::nullopt;
        default:
            if (!model.parts.empty())
                return commands::make("add_extrude", R"({"part":")" + model.parts.front()->id + R"(","width":"2 * )" + all.back()->name +
                                                         R"(","depth":7,"distance":3})");
            return std::nullopt;
        }
    });
    walk.places = {
        {.place = 13, .part = [](const Step &step, const Part &part) -> std::optional<std::string> {
             return commands::make("set_printer", step.below(3) ? R"({"printer":)" + part.source + "}" : "{}");
         }, .feature = {}},
        {.place = 14, .part = [](const Step &, const Part &part) -> std::optional<std::string> {
             return commands::make("set_stock", part.arg + R"(,"stock":)" + part.source + "}");
         }, .feature = {}},
    };
    // What chance could leave out comes now and then whatever it says: groups, sizes that share a parameter, and conditions.
    walk.scheduled = {
        [](const Step &step) -> std::optional<std::string> {
            if (step.number % 50 != 30 || step.model.parts.empty() || step.model.parts.front()->features.empty())
                return std::nullopt;
            // A condition that is met, so that the bodies stay for what comes later.
            for (const auto &parameter : step.model.parameters)
                if (parameter->kind == core::params::Kind::yes_no && parameter->scope == "document")
                    return commands::make("set_condition", R"({"feature":")" + step.model.parts.front()->features.back()->id +
                                                               R"(","parameter":")" + parameter->id + R"(","value":true})");
            return commands::make("add_parameter", R"({"name":"c)" + std::to_string(step.number) + R"(","formula":"yes"})");
        },
        [](const Step &step) -> std::optional<std::string> {
            if (step.number % 50 == 20 && !step.model.parameters.empty())
                return commands::make("arrange_parameters", R"({"parameters":[")" + step.model.parameters.back()->id + R"("],"group":"G","before":""})");
            return std::nullopt;
        },
        [](const Step &step) -> std::optional<std::string> {
            std::optional<std::string> command;
            if (const auto name = "q" + std::to_string(step.number); step.number % 50 == 45)
                for (const auto &part : step.model.parts)
                    for (const auto &feature : part->features)
                        if (feature->type == "extrude" && feature->params.contains("depth")) // one of a sketch has none
                            command = commands::make("use_parameter", R"({"places":[{"feature":")" + feature->id + R"(","field":"depth"}],"name":")" + name + "\"}");
            return command;
        },
    };
    return walk;
}

} // namespace walks
