#include "core/params/parameters.h"

#include "core/assembly/mate.h"
#include "core/assembly/mates.h"
#include "core/model.h"
#include "core/params/joint_limits.h"
#include "core/params/sizes.h"
#include "core/params/stock_sizes.h"

#include <algorithm>
#include <cstdio>
#include <deque>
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

/** The text of a member that is there. */
std::string member(const json::Value &value, std::string_view name) {
    const auto *found = value.member(name);
    const auto *text = found ? found->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** Works out parameters in the order of their uses, each once. */
class Settler {
  public:
    explicit Settler(const Model &model) : model_(model), names_(model) {
        for (std::size_t i = 0; i < model.parameters.size(); ++i)
            index_.emplace(model.parameters[i]->id, i);
        values_.resize(model.parameters.size());
        state_.resize(model.parameters.size(), State::waiting);
        used_.reserve(model.parameters.size());
        for (const auto &parameter : model.parameters)
            used_.push_back(names_.meanings(parameter->formula, formula_scope(*parameter)));
    }

    /** Marks the parameters with these IDs, those that use one of the values from outside, and all that use them, directly or not. */
    void reach(const std::vector<std::string> &ids) {
        const std::set<std::string, std::less<>> wanted(ids.begin(), ids.end());
        std::map<std::string, std::vector<std::size_t>, std::less<>> users;
        std::deque<std::size_t> todo;
        for (std::size_t i = 0; i < model_.parameters.size(); ++i) {
            bool starts = wanted.contains(model_.parameters[i]->id);
            for (const auto &id : used_[i]) {
                users[id].push_back(i);
                starts = starts || (!id.empty() && is_among(wanted, id));
            }
            if (starts)
                todo.push_back(i);
        }
        while (!todo.empty()) {
            const auto i = todo.front();
            todo.pop_front();
            if (!reached_.insert(i).second)
                continue;
            if (const auto found = users.find(model_.parameters[i]->id); found != users.end())
                todo.insert(todo.end(), found->second.begin(), found->second.end());
        }
    }

    /** Works out all that were reached. */
    void run() {
        for (std::size_t i = 0; i < model_.parameters.size(); ++i)
            if (reached_.contains(i) && state_[i] == State::waiting)
                work_out(i);
    }

    const std::vector<std::string> &order() const { return order_; }
    const std::set<std::size_t> &reached() const { return reached_; }
    const Result &result(std::size_t i) const { return *values_[i]; }

  private:
    enum class State { waiting, working, done };

    /**
     * Works out a parameter after all that it uses, directly or not. Those on the way are in a list and not on the stack,
     * because a chain can have any length.
     */
    void work_out(std::size_t start) {
        struct Step {
            std::size_t parameter, next = 0; ///< `next` is the place in its names of the one to look at.
        };
        std::vector<Step> steps{{start}};
        state_[start] = State::working;
        while (!steps.empty()) {
            auto &[i, next] = steps.back();
            if (next == used_[i].size()) {
                finish(i);
                steps.pop_back();
                continue;
            }
            const auto used = index_.find(used_[i][next++]);
            if (used != index_.end() && reached_.contains(used->second) && state_[used->second] == State::waiting) {
                state_[used->second] = State::working;
                steps.push_back({used->second});
            }
        }
    }

    /** Works out a parameter when all that it uses are done, but for those that use it themselves. */
    void finish(std::size_t i) {
        const auto &parameter = *model_.parameters[i];
        auto result = evaluate(parameter.formula, parameter.typed, [&](std::string_view name) -> std::optional<Result> {
            const auto scope = formula_scope(parameter);
            const auto found = index_.find(names_.meaning(name, scope));
            return found == index_.end() ? names_.value(name, scope) : value(found->second);
        });
        if (const auto *quantity = std::get_if<Quantity>(&result))
            result = as_kind(*quantity, parameter.kind);
        state_[i] = State::done;
        values_[i] = std::move(result);
        order_.push_back(parameter.name);
    }

    /** What a parameter is worth for one that uses it. */
    Result value(std::size_t i) const {
        if (!reached_.contains(i))
            return model_.parameters[i]->value;
        if (state_[i] == State::done)
            return *values_[i];
        const auto circle = loop_from(model_, model_.parameters[i]->id);
        return Problem{circle ? loop_text(*circle) : "This goes round in a circle", 0};
    }

    const Model &model_;
    const Names names_;
    std::map<std::string, std::size_t, std::less<>> index_; ///< By ID.
    std::vector<std::optional<Result>> values_;
    std::vector<State> state_;
    std::vector<std::vector<std::string>> used_; ///< The IDs of what the names in each formula stand for.
    std::set<std::size_t> reached_;
    std::vector<std::string> order_;
};

} // namespace

bool is_among(const std::set<std::string, std::less<>> &ids, const std::string &id) {
    if (ids.contains(id))
        return true;
    const auto point = id.rfind('.');
    return point != std::string::npos && ids.contains(std::string_view(id).substr(0, point));
}

Units typed_in(const Model &model) { return model.units == Units::mm ? Units::mm : Units::inch_fractions; }

void change_features(Model &model, const std::function<std::optional<Feature>(const Part &, const Feature &)> &changed) {
    for (auto &part : model.parts) {
        auto features = part->features;
        bool touched = false;
        for (auto &feature : features)
            if (auto copy = changed(*part, *feature)) {
                feature = std::make_shared<const Feature>(std::move(*copy));
                touched = true;
            }
        if (!touched)
            continue;
        Part copy = *part;
        copy.features = std::move(features);
        part = std::make_shared<const Part>(std::move(copy));
    }
}

namespace {

/** Works out the parameters that a change reaches, adds their IDs to `ids`, and gives their names in the order they were worked out. */
std::vector<std::string> settle_parameters(Model &model, const std::vector<std::string> &changed, std::set<std::string, std::less<>> &ids) {
    Settler settler(model);
    settler.reach(changed);
    settler.run();
    ids.insert(changed.begin(), changed.end());
    for (const auto i : settler.reached()) {
        ids.insert(model.parameters[i]->id);
        Parameter copy = *model.parameters[i];
        copy.value = settler.result(i);
        if (const auto *quantity = std::get_if<Quantity>(&copy.value))
            copy.last = *quantity;
        model.parameters[i] = std::make_shared<const Parameter>(std::move(copy));
    }
    return settler.order();
}

} // namespace

std::vector<std::string> settle(Model &model, const std::vector<std::string> &changed) {
    std::set<std::string, std::less<>> ids;
    auto order = settle_parameters(model, changed, ids);
    if (const auto milled = settle_stocks(model, ids); !milled.empty()) { // a milled size never stands on a stock, so this ends
        const auto more = settle_parameters(model, milled, ids);
        order.insert(order.end(), more.begin(), more.end());
    }
    const auto settled = model; // what the names stand for, while the features change
    const Names names(settled);
    change_features(model, [&](const Part &part, const Feature &feature) -> std::optional<Feature> {
        const auto formulas = formulas_of(feature);
        const bool uses_one = std::any_of(formulas.begin(), formulas.end(), [&](const auto &one) {
            const auto used = names.meanings(member(*one.formula, "formula"), part.id);
            return std::any_of(used.begin(), used.end(), [&](const std::string &id) { return is_among(ids, id); });
        });
        if (!uses_one)
            return std::nullopt;
        std::map<std::string, double> sizes;
        const Kinds kinds(feature);
        for (const auto &[field, formula] : feature.formulas) {
            const auto result = field_value(names, part.id, formula, kinds.of(field));
            if (const auto *quantity = std::get_if<Quantity>(&result); quantity && kinds.accepts(field, *quantity))
                sizes[field] = quantity->value;
        }
        auto sized = with_sizes(feature, sizes, display_of(settled));
        auto both = with_tolerances(sized ? *sized : feature, [&](const FieldFormula &one) {
            return field_value(names, part.id, *one.formula, one.kind);
        });
        return both ? std::move(both) : std::move(sized);
    });
    settle_limits(model, names, ids);
    return order;
}

void settle_all(Model &model) {
    std::vector<std::string> all;
    for (const auto &parameter : model.parameters)
        all.push_back(parameter->id);
    settle(model, all);
}

std::optional<std::vector<std::string>> loop_from(const Model &model, std::string_view id) {
    const Names names(model);
    std::map<std::string, std::string, std::less<>> came_from; // the ID before each one reached
    std::deque<std::string> todo{std::string(id)};
    const auto said = [&](const std::string &one) { return names.written(*names.parameter(one), PROJECT); };
    while (!todo.empty()) {
        const auto here = todo.front();
        todo.pop_front();
        const auto *parameter = names.parameter(here);
        if (!parameter)
            continue;
        for (const auto &next : names.meanings(parameter->formula, formula_scope(*parameter))) {
            if (next == id) {
                std::vector<std::string> path{said(next)};
                for (auto at = here; at != id; at = came_from[at])
                    path.push_back(said(at));
                path.push_back(said(next));
                std::reverse(path.begin(), path.end());
                return path;
            }
            if (came_from.emplace(next, here).second)
                todo.push_back(next);
        }
    }
    return std::nullopt;
}

std::string loop_text(const std::vector<std::string> &names) {
    // Every member of a loop keeps this text, so that a long one written in full would take the memory of its square.
    constexpr std::size_t MOST = 21, FIRST = 10, LAST = 2;
    const std::string arrow = " \xE2\x86\x92 ", dots = "\xE2\x80\xA6";
    std::string text = "This goes round in a circle: ";
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (names.size() > MOST && i == FIRST) {
            i = names.size() - LAST;
            text += arrow + dots + " " + std::to_string(i - FIRST) + " more " + dots;
        }
        text += (i ? arrow : "") + names[i];
    }
    return text;
}

std::map<std::string, std::vector<Use>, std::less<>> all_uses(const Model &model) {
    std::map<std::string, std::vector<Use>, std::less<>> result;
    const Names names(model);
    const auto add = [&](std::string_view formula, std::string_view scope, const Use &use) {
        const auto found = names.meanings(formula, scope);
        const std::set<std::string> each(found.begin(), found.end());
        for (const auto &id : each)
            if (!id.empty() && (use.kind != "parameter" || use.id != id))
                result[id].push_back(use);
    };
    for (const auto &parameter : model.parameters)
        add(parameter->formula, formula_scope(*parameter),
            {"parameter", parameter->id, "", parameter->name, "", parameter->scope == PROJECT ? "" : parameter->scope});
    for (const auto &stock : stocks_of(model))
        if (const auto *milling = milled(*stock))
            add(member(*milling, "formula"), PROJECT, {"stock", stock->id, "milled", stock->name, "Mill to", ""});
    for (const auto &limit : limit_formulas(model))
        add(member(limit.formula, "formula"), PROJECT, {"mate", limit.mate->id, limit.field, assembly::words(model, *limit.mate), limit.label, ""});
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->condition) // a use too (R-PRM-012 C7)
                result[feature->condition->parameter].push_back({"feature", feature->id, "condition", feature->name, "condition", part->id});
            if (feature->formulas.empty() && feature->tolerances.empty())
                continue;
            const Labels labels(*feature);
            for (const auto &one : formulas_of(*feature))
                add(member(*one.formula, "formula"), part->id,
                    {"feature", feature->id, one.field, feature->name, labels.said(one), part->id});
        }
    return result;
}

std::vector<Use> uses(const Model &model, std::string_view id) {
    auto all = all_uses(model);
    const auto found = all.find(id);
    return found == all.end() ? std::vector<Use>() : std::move(found->second);
}

Result field_value(const Names &names, std::string_view scope, const json::Value &formula, Kind field) {
    const auto typed = member(formula, "typed") == "in" ? Units::inch_fractions : Units::mm;
    auto result = evaluate(member(formula, "formula"), typed,
                           [&](std::string_view name) { return names.value(name, scope); });
    if (const auto *quantity = std::get_if<Quantity>(&result))
        return as_kind(*quantity, field);
    return result;
}

std::string formula_text(const json::Value &formula) { return member(formula, "formula"); }

std::string as_formula(const Quantity &value) {
    if (value.kind == Kind::yes_no)
        return value.value ? "yes" : "no";
    char digits[64];
    std::snprintf(digits, sizeof digits, "%.15g", value.value);
    std::string text = digits;
    if (value.kind == Kind::length)
        text += " mm";
    else if (value.kind == Kind::angle)
        text += " deg";
    return value.value < 0 ? "(" + text + ")" : text;
}

} // namespace core::params
