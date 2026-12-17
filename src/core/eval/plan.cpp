/**
 * @file
 * From a document to the steps that make its bodies.
 */
#include "core/eval/plan.h"

#include "core/params/parameters.h"

#include <array>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace eval {
namespace {

using core::params::Kind;
using NamesOf = std::function<const core::params::Names &()>;

/** Works out one length of a feature, or says in the step why that cannot be done, unless it says so already. */
void add_length(Step &step, const core::Feature &feature, const core::Part &part, const NamesOf &names_of,
                const std::string &name) {
    const auto formula = feature.formulas.find(name);
    if (formula == feature.formulas.end()) {
        step.values.emplace(name, *feature.params.at(name).as<double>());
        return;
    }
    const auto refuse = [&](std::string why) {
        if (!step.problem)
            step.problem = kernel::Failure{kernel::Error::bad_input, "The " + name + std::move(why)};
    };
    const auto value = core::params::field_value(names_of(), part.id, formula->second, Kind::length);
    if (const auto *problem = std::get_if<core::params::Problem>(&value))
        return refuse(": " + problem->reason);
    // The same limits as for a number that is typed. What is not greater is also no number.
    const auto length = std::get<core::params::Quantity>(value).value;
    if (!(length > 0.001 && length <= 1e6)) {
        std::array<char, 32> number{};
        std::snprintf(number.data(), number.size(), "%.6g", length);
        return refuse(std::string(" comes to ") + number.data() + " mm from its formula");
    }
    step.values.emplace(name, length);
}

} // namespace

void own_body(Plan &plan, Step step, std::string_view part) {
    std::string id = step.id;
    plan.bodies.push_back({std::move(id), std::string(part), {std::move(step)}});
}

Plan plan_of(const core::Model &model, std::string_view only) {
    Plan plan;
    std::optional<core::params::Names> names; // made for the first formula
    const NamesOf names_of = [&]() -> const core::params::Names & {
        if (!names)
            names.emplace(model);
        return *names;
    };
    const auto &types = registry();
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            const auto type = types.find(feature->type);
            if (type == types.end() || (!only.empty() && feature->id != only))
                continue;
            Step step{feature->id, feature->name, feature->type, {}, {}};
            for (const auto &name : type->second.sizes)
                add_length(step, *feature, *part, names_of, name);
            type->second.place(plan, std::move(step), part->id);
        }
    return plan;
}

} // namespace eval
