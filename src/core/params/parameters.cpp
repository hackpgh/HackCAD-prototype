#include "core/params/parameters.h"

#include <algorithm>
#include <cstdio>
#include <deque>
#include <map>
#include <set>
#include <utility>

namespace core::params {
namespace {

constexpr double SHORTEST = 0.001, LONGEST = 1e6; ///< What a length setting can be, as `length` in hc_schema.json.

/** The text of a member that is there. */
std::string member(const json::Value &value, std::string_view name) {
    const auto *found = value.member(name);
    const auto *text = found ? found->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** Small letters. */
std::string lower(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c; });
    return result;
}

/** Works out parameters in the order of their uses, each once. */
class Settler {
  public:
    explicit Settler(const Model &model) : model_(model) {
        for (std::size_t i = 0; i < model.parameters.size(); ++i)
            index_.emplace(model.parameters[i]->name, i);
        values_.resize(model.parameters.size());
        state_.resize(model.parameters.size(), State::waiting);
        names_.reserve(model.parameters.size());
        for (const auto &parameter : model.parameters)
            names_.push_back(names_in(parameter->formula));
    }

    /** Marks the parameters with these IDs and all that use them, directly or not. */
    void reach(const std::vector<std::string> &ids) {
        std::map<std::string, std::vector<std::size_t>, std::less<>> users;
        for (std::size_t i = 0; i < model_.parameters.size(); ++i)
            for (const auto &name : names_[i])
                users[name].push_back(i);
        std::deque<std::size_t> todo;
        for (std::size_t i = 0; i < model_.parameters.size(); ++i)
            if (std::find(ids.begin(), ids.end(), model_.parameters[i]->id) != ids.end())
                todo.push_back(i);
        while (!todo.empty()) {
            const auto i = todo.front();
            todo.pop_front();
            if (!reached_.insert(i).second)
                continue;
            if (const auto found = users.find(model_.parameters[i]->name); found != users.end())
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
            if (next == names_[i].size()) {
                finish(i);
                steps.pop_back();
                continue;
            }
            const auto used = index_.find(names_[i][next++]);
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
            const auto found = index_.find(name);
            if (found == index_.end())
                return std::nullopt;
            return value(found->second);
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
        const auto circle = loop_from(model_, model_.parameters[i]->name);
        return Problem{circle ? loop_text(*circle) : "This goes round in a circle", 0};
    }

    const Model &model_;
    std::map<std::string, std::size_t, std::less<>> index_;
    std::vector<std::optional<Result>> values_;
    std::vector<State> state_;
    std::vector<std::vector<std::string>> names_; ///< That each formula uses.
    std::set<std::size_t> reached_;
    std::vector<std::string> order_;
};

} // namespace

Lookup lookup(const Model &model) {
    return [&model](std::string_view name) -> std::optional<Result> {
        if (const auto *parameter = named(model, name))
            return parameter->value;
        return std::nullopt;
    };
}

const Parameter *named(const Model &model, std::string_view name, bool any_case) {
    for (const auto &parameter : model.parameters)
        if (parameter->name == name || (any_case && lower(parameter->name) == lower(name)))
            return parameter.get();
    return nullptr;
}

std::vector<std::string> settle(Model &model, const std::vector<std::string> &changed) {
    Settler settler(model);
    settler.reach(changed);
    settler.run();
    std::set<std::string, std::less<>> names;
    for (const auto i : settler.reached()) {
        names.insert(model.parameters[i]->name);
        Parameter copy = *model.parameters[i];
        copy.value = settler.result(i);
        model.parameters[i] = std::make_shared<const Parameter>(std::move(copy));
    }
    for (auto &part : model.parts) {
        bool touched = false;
        auto features = part->features;
        for (auto &feature : features) {
            const bool uses_one = std::any_of(feature->formulas.begin(), feature->formulas.end(), [&](const auto &field) {
                const auto used = names_in(member(field.second, "formula"));
                return std::any_of(used.begin(), used.end(), [&](const std::string &name) { return names.contains(name); });
            });
            if (!uses_one)
                continue;
            Feature copy = *feature;
            for (const auto &[field, formula] : copy.formulas) {
                const auto result = field_value(model, formula, Kind::length);
                if (const auto *quantity = std::get_if<Quantity>(&result);
                    quantity && quantity->value > SHORTEST && quantity->value <= LONGEST)
                    copy.params[field] = json::Value{quantity->value};
            }
            feature = std::make_shared<const Feature>(std::move(copy));
            touched = true;
        }
        if (touched) {
            Part copy = *part;
            copy.features = std::move(features);
            part = std::make_shared<const Part>(std::move(copy));
        }
    }
    return settler.order();
}

void settle_all(Model &model) {
    std::vector<std::string> all;
    for (const auto &parameter : model.parameters)
        all.push_back(parameter->id);
    settle(model, all);
}

std::optional<std::vector<std::string>> loop_from(const Model &model, std::string_view name) {
    std::map<std::string, std::string, std::less<>> came_from; // the name before each one reached
    std::deque<std::string> todo{std::string(name)};
    while (!todo.empty()) {
        const auto here = todo.front();
        todo.pop_front();
        const auto *parameter = named(model, here);
        if (!parameter)
            continue;
        for (const auto &next : names_in(parameter->formula)) {
            if (next == name) {
                std::vector<std::string> path{next};
                for (auto at = here; at != name; at = came_from[at])
                    path.push_back(at);
                path.push_back(std::string(name));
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

std::vector<Use> uses(const Model &model, std::string_view name) {
    std::vector<Use> result;
    const auto names = [&](std::string_view formula) {
        const auto found = names_in(formula);
        return std::find(found.begin(), found.end(), name) != found.end();
    };
    for (const auto &parameter : model.parameters)
        if (parameter->name != name && names(parameter->formula))
            result.push_back({"parameter", parameter->id, "", parameter->name});
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            for (const auto &[field, formula] : feature->formulas)
                if (names(member(formula, "formula")))
                    result.push_back({"feature", feature->id, field, feature->name});
    return result;
}

Result field_value(const Model &model, const json::Value &formula, Kind field) {
    const auto typed = member(formula, "typed") == "in" ? Units::inch_fractions : Units::mm;
    auto result = evaluate(member(formula, "formula"), typed, lookup(model));
    if (const auto *quantity = std::get_if<Quantity>(&result))
        return as_kind(*quantity, field);
    return result;
}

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
