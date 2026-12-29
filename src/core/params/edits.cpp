#include "core/params/edits.h"

#include "core/assembly/mate.h"
#include "core/assembly/mates.h"
#include "core/params/joint_limits.h"
#include "core/params/sizes.h"
#include "core/params/stock_sizes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

/** What a parameter or a setting is worth in the kind it has; nothing when it has no value. */
std::optional<double> worth(const Result &result) {
    const auto *value = std::get_if<Quantity>(&result);
    return value ? std::optional(value->value) : std::nullopt;
}

/** One formula of a model, with the scope of its names and what people call its place. */
struct Place {
    std::string key, scope, formula;
    std::optional<double> value;
    std::string owner;                              ///< The name of the part, the stock or the joint; empty for the project.
    std::string field;                              ///< The name of the parameter, or the setting of the feature.
    std::shared_ptr<const Feature> feature = {};    ///< Null for a parameter.
    std::string end = {};                           ///< Of a value of a tolerance: which, as FieldFormula::end.

    /** As "Front (Extrude 1: depth)". Worked out only when it is said: for a sketch that takes reading it. */
    std::string said() const {
        if (feature)
            return owner + " (" + feature->name + ": " + Labels(*feature).said({field, end, {}, nullptr}) + ")";
        return owner.empty() ? field : owner + " (" + field + ")";
    }
};

/** Every formula of a model. */
std::vector<Place> places(const Model &model) {
    const Names names(model);
    std::vector<Place> result;
    for (const auto &parameter : model.parameters) {
        result.push_back({parameter->id, std::string(formula_scope(*parameter)), parameter->formula, worth(parameter->value),
                          names.part_name(parameter->scope), parameter->name});
    }
    for (const auto &stock : stocks_of(model))
        if (const auto *milling = milled(*stock))
            result.push_back({"stock:" + stock->id, std::string(PROJECT), formula_text(*milling),
                              worth(field_value(names, PROJECT, *milling, Kind::length)), stock->name, "Mill to"});
    for (const auto &limit : limit_formulas(model))
        result.push_back({limit.mate->id + "/" + limit.field, std::string(PROJECT), formula_text(limit.formula),
                          worth(field_value(names, PROJECT, limit.formula, limit.kind)), assembly::words(model, *limit.mate), limit.label});
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            for (const auto &[field, end, kind, formula] : formulas_of(*feature))
                result.push_back({feature->id + "/" + field + (end.empty() ? "" : "/" + end), part->id, formula_text(*formula),
                                  worth(field_value(names, part->id, *formula, kind)), part->name, field, feature, end});
    return result;
}

} // namespace

const std::string &text_of(const json::Value &args, std::string_view name) { return *args.member(name)->as<std::string>(); }

const std::string *optional_text(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    return found ? found->as<std::string>() : nullptr;
}

std::size_t place(const Model &model, std::string_view id) {
    const auto found = std::find_if(model.parameters.begin(), model.parameters.end(), [&](const auto &p) { return p->id == id; });
    return static_cast<std::size_t>(found - model.parameters.begin());
}

void change(Model &model, std::size_t i, const std::function<void(Parameter &)> &how) {
    Parameter copy = *model.parameters[i];
    how(copy);
    model.parameters[i] = std::make_shared<const Parameter>(std::move(copy));
}

std::string insert(Model &model, Parameter parameter) {
    parameter.id = "parameter-" + std::to_string(++model.last_numbers["parameter"]);
    auto at = model.parameters.end();
    if (!parameter.group.empty()) {
        const auto last = std::find_if(model.parameters.rbegin(), model.parameters.rend(), [&](const auto &p) {
            return p->group == parameter.group && p->scope == parameter.scope;
        });
        if (last != model.parameters.rend())
            at = last.base();
    }
    const auto id = parameter.id;
    model.parameters.insert(at, std::make_shared<const Parameter>(std::move(parameter)));
    return id;
}

std::optional<std::string> refused_name(const Model &model, const std::string &name, std::string_view scope, std::string_view self) {
    if (auto problem = name_problem(name))
        return problem;
    const auto *other = named(model, name, true, scope);
    if (!other || other->id == self)
        return std::nullopt;
    const auto *part = part_of(model, scope);
    return "There is already a parameter called " + other->name + (part ? " in the part " + part->name : "");
}

std::vector<std::string> rewrite(Model &model, const Names &before, const Rewriting &with) {
    const auto rewritten = [&](const std::string &formula, std::string_view scope) {
        return replace_names(formula, [&](const std::string &name) -> std::optional<std::string> {
            const auto id = before.meaning(name, scope);
            return id.empty() ? std::nullopt : with(id, scope);
        });
    };
    std::vector<std::string> changed;
    for (std::size_t i = 0; i < model.parameters.size(); ++i) {
        const auto &parameter = *model.parameters[i];
        const auto *was = before.parameter(parameter.id);
        auto formula = rewritten(parameter.formula, formula_scope(was ? *was : parameter));
        if (formula == parameter.formula)
            continue;
        change(model, i, [&](Parameter &p) { p.formula = std::move(formula); });
        changed.push_back(model.parameters[i]->id);
    }
    const auto with_text = [](const json::Value &formula, std::string text) {
        auto object = *formula.as<json::Object>();
        object["formula"] = json::Value{std::move(text)};
        return json::Value{std::move(object)};
    };
    change_stocks(model, [&](const std::shared_ptr<const Source> &stock, const std::string &) {
        const auto *milling = milled(*stock);
        const auto text = milling ? formula_text(*milling) : std::string();
        auto after = milling ? rewritten(text, PROJECT) : text;
        if (after == text)
            return stock;
        Source copy = *stock;
        copy.unknown["milled"] = with_text(*milling, std::move(after));
        return std::make_shared<const Source>(std::move(copy));
    });
    change_limits(model, [&](const json::Value &formula) -> std::optional<json::Value> {
        const auto text = formula_text(formula);
        auto after = rewritten(text, PROJECT);
        return after == text ? std::nullopt : std::optional(with_text(formula, std::move(after)));
    });
    change_features(model, [&](const Part &part, const Feature &feature) {
        return with_formulas(feature, [&](const std::string &text) { return rewritten(text, part.id); });
    });
    return changed;
}

std::vector<std::string> follow_names(const Model &before, Model &after, const std::vector<std::string> &ids) {
    const Model renamed = after;
    const Names names(renamed);
    return rewrite(after, Names(before), [&](const std::string &id, std::string_view scope) -> std::optional<std::string> {
        const auto *parameter = std::find(ids.begin(), ids.end(), id) == ids.end() ? nullptr : names.parameter(id);
        return parameter ? std::optional(names.written(*parameter, scope)) : std::nullopt;
    });
}

std::vector<std::string> misread(const Model &before, const Model &after, const std::map<std::string, std::string> &became) {
    const Names old(before), now(after);
    std::map<std::string, Place> by_key;
    for (auto &place : places(after))
        by_key.emplace(place.key, place);
    std::vector<std::string> result;
    for (const auto &place : places(before)) {
        const auto found = by_key.find(place.key);
        if (found == by_key.end())
            continue;
        std::set<std::string> expected, gained;
        bool had_none = false;
        for (const auto &id : old.meanings(place.formula, place.scope)) {
            const auto other = became.find(id);
            const auto &meant = other == became.end() ? id : other->second;
            had_none = had_none || id.empty();
            if (!meant.empty())
                expected.insert(meant);
        }
        for (const auto &id : now.meanings(found->second.formula, found->second.scope))
            if (!id.empty() && !expected.erase(id))
                gained.insert(id);
        if (!expected.empty() || (!gained.empty() && !had_none))
            result.push_back(place.said());
    }
    return result;
}

std::string in_short(const std::vector<std::string> &places) {
    constexpr std::size_t MOST = 3;
    std::string result;
    const auto shown = places.size() > MOST + 1 ? MOST : places.size();
    for (std::size_t i = 0; i < shown; ++i)
        result += (i == 0 ? "" : i + 1 == places.size() ? " and " : ", ") + places[i];
    return shown < places.size() ? result + " and " + std::to_string(places.size() - shown) + " more" : result;
}

std::optional<Refusal> check(const Model &model, const Parameter &parameter) {
    if (const auto circle = loop_from(model, parameter.id))
        return Refusal{loop_text(*circle)};
    if (const auto *problem = std::get_if<Problem>(&parameter.value))
        return Refusal{problem->reason};
    return std::nullopt;
}

std::vector<std::optional<double>> all_values(const Model &model, std::string_view besides) {
    std::vector<std::optional<double>> result;
    for (const auto &place : places(model))
        if (place.key != besides)
            result.push_back(place.value);
    return result;
}

bool same(const std::vector<std::optional<double>> &a, const std::vector<std::optional<double>> &b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto &x, const auto &y) {
        return x.has_value() == y.has_value() && (!x || std::abs(*x - *y) <= 1e-9 * std::max(1.0, std::abs(*x)));
    });
}

std::vector<std::string> lost(const Model &before, const Model &after) {
    std::set<std::string> without;
    for (const auto &place : places(after))
        if (!place.value)
            without.insert(place.key);
    std::vector<std::string> result;
    for (const auto &place : places(before))
        if (place.value && without.contains(place.key))
            result.push_back(place.said());
    return result;
}

} // namespace core::params
