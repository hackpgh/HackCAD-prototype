#include "core/params/views.h"

#include "core/profiles.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace core::params {
namespace {

/** The units that a project's plain numbers count in; both sorts of inches count as one. */
Units typed_in(const Model &model) { return model.units == Units::mm ? Units::mm : Units::inch_fractions; }

/** A result as the schema describes it. */
json::Value write(const Result &result, const Display &display) {
    if (const auto *problem = std::get_if<Problem>(&result))
        return {json::Object{{"reason", {problem->reason}}, {"position", {static_cast<double>(problem->position)}}}};
    const auto &value = std::get<Quantity>(result);
    auto shown = show(value, display);
    return {json::Object{{"kind", {std::string(name_of(value.kind))}},
                         {"value", {value.value}},
                         {"shown", {std::move(shown.text)}},
                         {"rounded", {shown.rounded}},
                         {"other", {std::move(shown.other)}}}};
}

} // namespace

Shown show(const Quantity &value, const Display &display) {
    if (value.kind == Kind::yes_no)
        return {value.value != 0 ? "yes" : "no", "", false};
    if (value.kind != Kind::length) {
        auto number = show_length(value.value, {Units::mm, value.kind == Kind::number});
        return {number.text + (value.kind == Kind::angle ? "\xC2\xB0" : ""), "", number.rounded};
    }
    auto here = show_length(value.value, display);
    if (display.units != Units::mm)
        return {here.text + " in", show_in_other_units(value.value, display), here.rounded};
    auto inches = show_length(value.value, {Units::inch_decimals});
    if (const auto point = inches.text.find('.'); point != std::string::npos) { // 0.750 is 0.75 here
        inches.text.erase(inches.text.find_last_not_of('0') + 1);
        if (inches.text.size() == point + 1)
            inches.text.pop_back();
    }
    return {here.text + " mm", (inches.rounded ? "\xE2\x89\x88 " : "") + inches.text + " in", here.rounded};
}

std::string shown_formula(const Model &model, const Parameter &parameter) {
    const auto present = typed_in(model);
    const auto *value = std::get_if<Quantity>(&parameter.value);
    const auto places = plain_numbers(parameter.formula);
    constexpr std::size_t MOST = 10; // 2 to this power ways are tried
    if (unit_of(parameter.typed) == unit_of(present) || !value || parameter.kind != Kind::length || places.empty())
        return parameter.formula;
    const auto names = lookup(model);
    const auto same = [&](const std::string &formula) {
        const auto result = evaluate(formula, present, names);
        const auto *quantity = std::get_if<Quantity>(&result);
        if (!quantity)
            return false;
        const auto length = as_kind(*quantity, Kind::length);
        const auto *now = std::get_if<Quantity>(&length);
        return now && std::abs(now->value - value->value) <= 1e-9 * std::max(1.0, std::abs(value->value));
    };
    if (places.size() > MOST)
        return parameter.formula;
    // The fewest units that give the same length again.
    const std::string unit = parameter.typed == Units::mm ? " mm" : " in";
    for (int count = 0; count <= static_cast<int>(places.size()); ++count)
        for (unsigned which = 0; which < 1U << places.size(); ++which) {
            if (std::popcount(which) != count)
                continue;
            auto formula = parameter.formula;
            for (auto i = places.size(); i-- > 0;)
                if (which & 1U << i)
                    formula.insert(places[i], unit);
            if (same(formula))
                return formula;
        }
    return parameter.formula;
}

json::Value read_parameters(const Session &session, const json::Value &) {
    const auto model = session.document().snapshot();
    const auto display = display_of(*model);
    json::Array all;
    for (const auto &parameter : model->parameters) {
        json::Array used;
        for (auto &use : uses(*model, parameter->name))
            used.push_back({json::Object{{"kind", {std::move(use.kind)}}, {"id", {std::move(use.id)}},
                                         {"name", {std::move(use.name)}}, {"field", {std::move(use.field)}}}});
        all.push_back({json::Object{{"id", {parameter->id}},
                                    {"name", {parameter->name}},
                                    {"formula", {parameter->formula}},
                                    {"text", {shown_formula(*model, *parameter)}},
                                    {"kind", {std::string(name_of(parameter->kind))}},
                                    {"scope", {parameter->scope}},
                                    {"group", {parameter->group}},
                                    {"result", write(parameter->value, display)},
                                    {"uses", {std::move(used)}}}});
    }
    return {json::Object{{"parameters", {std::move(all)}}}};
}

json::Value read_expression(const Session &session, const json::Value &args) {
    auto model = *session.document().snapshot();
    const auto display = display_of(model);
    const auto &formula = *args.member("formula")->as<std::string>();
    const auto *kind = args.member("kind");
    const auto *own = args.member("parameter");
    auto result = evaluate(formula, typed_in(model), lookup(model));
    if (own && std::holds_alternative<Quantity>(result)) // the same with the formula in its place, where a loop shows
        for (auto &parameter : model.parameters)
            if (parameter->id == *own->as<std::string>()) {
                Parameter changed = *parameter;
                changed.formula = formula;
                const auto name = changed.name;
                parameter = std::make_shared<const Parameter>(std::move(changed));
                if (const auto circle = loop_from(model, name))
                    result = Problem{loop_text(*circle), 0};
                break;
            }
    if (const auto *value = std::get_if<Quantity>(&result); value && kind)
        result = as_kind(*value, *kind_named(*kind->as<std::string>()));
    return write(result, display);
}

} // namespace core::params
