#include "core/params/views.h"

#include "core/params/commands.h"
#include "core/params/reuse.h"
#include "core/params/sets.h"
#include "core/profiles.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

/** Where something is used, as the schema describes it. */
json::Value write(const std::vector<Use> &uses) {
    json::Array result;
    for (const auto &use : uses)
        result.push_back({json::Object{{"kind", {use.kind}}, {"id", {use.id}}, {"name", {use.name}},
                                       {"field", {use.field}}, {"label", {use.label}}, {"part", {use.part}}}});
    return {std::move(result)};
}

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

namespace {

/** A formula whose plain numbers count in `typed`, as text that gives the same length in the present units. */
std::string in_present_units(const Model &model, const std::string &text, Units typed, std::string_view scope, const Quantity *value) {
    const auto present = typed_in(model);
    if (unit_of(typed) == unit_of(present) || !value || value->kind != Kind::length)
        return text;
    const auto places = plain_numbers(text);
    constexpr std::size_t MOST = 10; // 2 to this power ways are tried
    if (places.empty())
        return text;
    const auto names = lookup(model, scope);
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
        return text;
    // The fewest units that give the same length again.
    const std::string unit = typed == Units::mm ? " mm" : " in";
    for (int count = 0; count <= static_cast<int>(places.size()); ++count)
        for (unsigned which = 0; which < 1U << places.size(); ++which) {
            if (std::popcount(which) != count)
                continue;
            auto formula = text;
            for (auto i = places.size(); i-- > 0;)
                if (which & 1U << i)
                    formula.insert(places[i], unit);
            if (same(formula))
                return formula;
        }
    return text;
}

} // namespace

std::string shown_formula(const Model &model, const Parameter &parameter) {
    return in_present_units(model, parameter.formula, parameter.typed, formula_scope(parameter),
                            parameter.kind == Kind::length ? std::get_if<Quantity>(&parameter.value) : nullptr);
}

std::string shown_formula(const Model &model, const json::Value &formula, std::string_view part, const Quantity &value) {
    const auto *typed = formula.member("typed");
    const bool inches = typed && typed->as<std::string>() && *typed->as<std::string>() == "in";
    return in_present_units(model, formula_text(formula), inches ? Units::inch_fractions : Units::mm, part, &value);
}

std::string written_size(const Model &model, const Quantity &size) {
    char text[64];
    std::snprintf(text, sizeof text, "%.12g", size.kind == Kind::length ? size.value / unit_of(typed_in(model)) : size.value);
    return text;
}

json::Value read_parameters(const Session &session, const json::Value &) {
    const auto model = session.document().snapshot();
    const auto display = display_of(*model);
    const auto used = all_uses(*model);
    const auto uses_of = [&](const std::string &id) {
        const auto found = used.find(id);
        return write(found == used.end() ? std::vector<Use>{} : found->second);
    };
    json::Array all, outside;
    for (const auto &parameter : model->parameters) {
        json::Object row{{"id", {parameter->id}},
                         {"name", {parameter->name}},
                         {"formula", {parameter->formula}},
                         {"text", {shown_formula(*model, *parameter)}},
                         {"kind", {std::string(name_of(parameter->kind))}},
                         {"scope", {parameter->scope}},
                         {"exposed", {parameter->exposed}},
                         {"group", {parameter->group}},
                         {"result", write(parameter->value, display)},
                         {"uses", uses_of(parameter->id)}};
        if (parameter->last && std::holds_alternative<Problem>(parameter->value))
            row.emplace("last", json::Value{show(*parameter->last, display).text});
        if (const auto *hidden = parameter->scope == PROJECT ? nullptr : named(*model, parameter->name))
            if (const auto *value = std::get_if<Quantity>(&hidden->value))
                row.emplace("hides", json::Value{show(*value, display).text});
        all.push_back({std::move(row)});
    }
    for (const auto &given : given_values(*model)) {
        const auto name = [&] { // `stock.name`, which people read and formulas cannot
            return json::Value{json::Object{{"kind", {std::string("text")}}, {"value", {0.0}}, {"shown", {given.source->name}},
                                            {"rounded", {false}}, {"other", {std::string()}}}};
        };
        outside.push_back({json::Object{{"id", {given.id}},
                                        {"name", {given.name}},
                                        {"part", {given.part}},
                                        {"source", {json::Object{{"id", {given.source->id}}, {"name", {given.source->name}}}}},
                                        {"result", given.is_name ? name() : write(Quantity{Kind::length, given.value}, display)},
                                        {"uses", uses_of(given.id)}}});
    }
    return {json::Object{{"parameters", {std::move(all)}}, {"outside", {std::move(outside)}}}};
}

json::Value read_expression(const Session &session, const json::Value &given) {
    auto begun = begin(*session.document().snapshot(), given);
    if (const auto *refused = std::get_if<Refusal>(&begun))
        return write(Problem{refused->reason, 0}, {});
    auto &[model, args] = std::get<Begun>(begun);
    const auto display = display_of(model);
    const auto &formula = *args.member("formula")->as<std::string>();
    const auto *kind = args.member("kind");
    const auto *own = args.member("parameter");
    const auto *owner = args.member("owner");
    std::string scope(PROJECT);
    if (owner) // a part, or a feature in one
        for (const auto &part : model.parts)
            if (const auto &id = *owner->as<std::string>();
                part->id == id || std::any_of(part->features.begin(), part->features.end(), [&](const auto &f) { return f->id == id; }))
                scope = part->id;
    const auto edited = std::find_if(model.parameters.begin(), model.parameters.end(),
                                     [&](const auto &parameter) { return own && parameter->id == *own->as<std::string>(); });
    if (edited != model.parameters.end())
        scope = formula_scope(**edited);
    const auto known = lookup(model, scope);
    auto result = evaluate(formula, typed_in(model), known);
    json::Array unknown; // the names that stand for nothing, which somebody may want to make parameters of
    if (std::holds_alternative<Problem>(result))
        for (const auto &name : names_in(formula))
            if (name.find('.') == std::string::npos && !known(name))
                unknown.push_back({name});
    if (edited != model.parameters.end() && std::holds_alternative<Quantity>(result)) {
        // The same with the formula in its place, where a loop shows.
        Parameter changed = **edited;
        changed.formula = formula;
        *edited = std::make_shared<const Parameter>(std::move(changed));
        if (const auto circle = loop_from(model, (*edited)->id))
            result = Problem{loop_text(*circle), 0};
    }
    if (const auto *value = std::get_if<Quantity>(&result); value && kind)
        result = as_kind(*value, *kind_named(*kind->as<std::string>()));
    auto written = write(result, display);
    if (unknown.empty())
        return written;
    auto members = *written.as<json::Object>();
    members["unknown"] = {std::move(unknown)};
    return {std::move(members)};
}

std::vector<NamedView> views() {
    return {{"parameters", &read_parameters}, {"expression", &read_expression}, {"parameter_set", &read_set},
            {"parameter_paste", &read_paste}, {"shared_size", &read_shared_size}};
}

} // namespace core::params
