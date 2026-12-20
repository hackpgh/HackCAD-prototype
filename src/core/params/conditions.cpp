#include "core/params/conditions.h"

#include "core/params/edits.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/project_commands.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

/** The parameter of a condition; null when it is gone. */
const Parameter *parameter_of(const Model &model, const Condition &condition) {
    for (const auto &parameter : model.parameters)
        if (parameter->id == condition.parameter)
            return parameter.get();
    return nullptr;
}

/** The part that a feature is in; null when there is none. */
const Part *part_with(const Model &model, const std::string &feature) {
    for (const auto &part : model.parts)
        for (const auto &one : part->features)
            if (one->id == feature)
                return part.get();
    return nullptr;
}

/** Gives a feature a condition, or takes it away (C1, C5). */
Outcome set_condition(const Model &before, const json::Value &args) {
    const auto &feature = text_of(args, "feature");
    std::optional<Condition> condition;
    if (const auto *id = optional_text(args, "parameter")) {
        const auto *value = args.member("value");
        condition = Condition{*id, !value || *value->as<bool>()};
        const auto *parameter = parameter_of(before, *condition);
        if (!parameter)
            return Refusal{"`args.parameter` names no parameter in this document: " + *id};
        if (parameter->kind != Kind::yes_no)
            return Refusal{"A condition needs a yes/no parameter"};
        const auto *part = part_with(before, feature);
        if (part && parameter->scope != PROJECT && parameter->scope != part->id)
            return Refusal{parameter->name + " is a parameter of another part"};
    }
    return project_commands::with_feature(before, feature, [&](Applied &, auto &features, std::size_t i) {
        project_commands::replace(features[i], [&](Feature &changed) { changed.condition = condition; });
    });
}

} // namespace

std::optional<std::string> condition_text(const Model &model, const Feature &feature) {
    if (!feature.condition)
        return std::nullopt;
    const auto *parameter = parameter_of(model, *feature.condition);
    return (parameter ? parameter->name : feature.condition->parameter) + (feature.condition->value ? " = yes" : " = no");
}

bool is_off(const Model &model, const Feature &feature) {
    if (!feature.condition)
        return false;
    const auto *parameter = parameter_of(model, *feature.condition);
    const auto *value = parameter ? std::get_if<Quantity>(&parameter->value) : nullptr;
    return !value || value->kind != Kind::yes_no || (value->value != 0) != feature.condition->value;
}

std::vector<Command> condition_commands() { return {{"set_condition", &set_condition}}; }

void replace_conditions(Model &model, const Parameter &gone, const Parameter *other) {
    const auto *value = std::get_if<Quantity>(&gone.value);
    change_features(model, [&](const Part &, const Feature &feature) -> std::optional<Feature> {
        if (!feature.condition || feature.condition->parameter != gone.id)
            return std::nullopt;
        Feature copy = feature;
        if (other) {
            copy.condition->parameter = other->id;
            return copy;
        }
        if (!value || (value->value != 0) != feature.condition->value)
            copy.suppressed = true;
        copy.condition.reset();
        return copy;
    });
}

} // namespace core::params
