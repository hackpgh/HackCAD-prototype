#include "core/params/commands.h"

#include "core/params/parameters.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace core::params {
namespace {

using Outcome = std::variant<Applied, Refusal>;

constexpr double SHORTEST = 0.001, LONGEST = 1e6; ///< As `length` in hc_schema.json.

const std::string &text(const json::Value &args, std::string_view name) { return *args.member(name)->as<std::string>(); }

/** The text of an argument that may be missing. */
const std::string *optional_text(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    return found ? found->as<std::string>() : nullptr;
}

/** The unit that plain numbers are typed in now: inches in both inch units. */
Units typed_in(const Model &model) { return model.units == Units::mm ? Units::mm : Units::inch_fractions; }

/** The place of the parameter with an ID; the number of parameters when there is none. */
std::size_t place(const Model &model, std::string_view id) {
    const auto found = std::find_if(model.parameters.begin(), model.parameters.end(), [&](const auto &p) { return p->id == id; });
    return static_cast<std::size_t>(found - model.parameters.begin());
}

/** Why a name cannot be given to a parameter, besides the one with the ID `self`. */
std::optional<std::string> refused_name(const Model &model, const std::string &name, std::string_view self = {}) {
    if (auto problem = name_problem(name))
        return problem;
    if (const auto *other = named(model, name, true); other && other->id != self)
        return "There is already a parameter called " + other->name;
    return std::nullopt;
}

/** Replaces a parameter by a changed copy. */
template <typename Change> void change(Model &model, std::size_t i, Change how) {
    Parameter copy = *model.parameters[i];
    how(copy);
    model.parameters[i] = std::make_shared<const Parameter>(std::move(copy));
}

/** Puts a text in the place of a name in every formula; gives the IDs of the parameters that changed. */
std::vector<std::string> rewrite(Model &model, const std::string &name, const std::string &with) {
    std::vector<std::string> changed;
    for (std::size_t i = 0; i < model.parameters.size(); ++i) {
        auto formula = replace_name(model.parameters[i]->formula, name, with);
        if (formula == model.parameters[i]->formula)
            continue;
        change(model, i, [&](Parameter &p) { p.formula = std::move(formula); });
        changed.push_back(model.parameters[i]->id);
    }
    for (auto &part : model.parts) {
        auto features = part->features;
        bool touched = false;
        for (auto &feature : features) {
            auto formulas = feature->formulas;
            bool changed_here = false;
            for (auto &[field, formula] : formulas) {
                auto object = *formula.as<json::Object>();
                const auto before = *object["formula"].as<std::string>();
                auto after = replace_name(before, name, with);
                changed_here = changed_here || after != before;
                object["formula"] = json::Value{std::move(after)};
                formula = json::Value{std::move(object)};
            }
            if (!changed_here)
                continue;
            Feature copy = *feature;
            copy.formulas = std::move(formulas);
            feature = std::make_shared<const Feature>(std::move(copy));
            touched = true;
        }
        if (touched) {
            Part copy = *part;
            copy.features = std::move(features);
            part = std::make_shared<const Part>(std::move(copy));
        }
    }
    return changed;
}

/** The refusal for a parameter that a change leaves in a loop or without a value; nothing when it has one. */
std::optional<Refusal> check(const Model &model, const Parameter &parameter) {
    if (const auto circle = loop_from(model, parameter.name))
        return Refusal{loop_text(*circle)};
    if (const auto *problem = std::get_if<Problem>(&parameter.value))
        return Refusal{problem->reason};
    return std::nullopt;
}

/** What a parameter or a setting is worth in the kind it has; nothing when it has no value. */
std::optional<double> worth(const Result &result) {
    const auto *value = std::get_if<Quantity>(&result);
    return value ? std::optional(value->value) : std::nullopt;
}

/** The values of all parameters besides the one with an ID, and of all settings with a formula, in their order. */
std::vector<std::optional<double>> all_values(const Model &model, std::string_view besides = {}) {
    std::vector<std::optional<double>> result;
    for (const auto &parameter : model.parameters)
        if (parameter->id != besides)
            result.push_back(worth(parameter->value));
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            for (const auto &entry : feature->formulas)
                result.push_back(worth(field_value(model, entry.second, Kind::length)));
    return result;
}

/** Whether two lists say the same, but for the last digits. */
bool same(const std::vector<std::optional<double>> &a, const std::vector<std::optional<double>> &b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto &x, const auto &y) {
        return x.has_value() == y.has_value() && (!x || std::abs(*x - *y) <= 1e-9 * std::max(1.0, std::abs(*x)));
    });
}

/** Whether everything that has a value in one model has one in the other. */
bool none_lost(const Model &before, const Model &after) {
    const auto a = all_values(before), b = all_values(after);
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto &x, const auto &y) { return !x || y; });
}

/** Adds a parameter at the end, or at the end of its group. */
Outcome add_parameter(const Model &before, const json::Value &args) {
    Applied result{before, text(args, "name")};
    auto &model = result.model;
    if (auto problem = refused_name(model, result.name))
        return Refusal{*problem};
    const auto *kind = optional_text(args, "kind");
    const auto *group = optional_text(args, "group");
    Parameter parameter{"parameter-" + std::to_string(++model.last_numbers["parameter"]), result.name, text(args, "formula"),
                        kind ? *kind_named(*kind) : Kind::number, typed_in(model), "document", group ? *group : ""};
    if (!kind) { // the kind of what it comes to
        auto value = evaluate(parameter.formula, parameter.typed, lookup(model));
        if (const auto *quantity = std::get_if<Quantity>(&value))
            parameter.kind = quantity->kind;
    }
    auto at = model.parameters.end();
    if (!parameter.group.empty()) {
        const auto last = std::find_if(model.parameters.rbegin(), model.parameters.rend(), [&](const auto &p) { return p->group == parameter.group; });
        if (last != model.parameters.rend())
            at = last.base();
    }
    const auto id = parameter.id;
    model.parameters.insert(at, std::make_shared<const Parameter>(std::move(parameter)));
    settle(model, {id});
    if (auto refused = check(model, *model.parameters[place(model, id)]))
        return *refused;
    return result;
}

/** Gives a parameter another formula, kind or group; refused when it would have no value (R-PRM-001 C8). */
Outcome edit_parameter(const Model &before, const json::Value &args) {
    const auto i = place(before, text(args, "parameter"));
    if (i == before.parameters.size())
        return Refusal{"`args.parameter` names no parameter in this document: " + text(args, "parameter")};
    Applied result{before, before.parameters[i]->name};
    auto &model = result.model;
    const auto *formula = optional_text(args, "formula");
    const auto *kind = optional_text(args, "kind");
    const auto *group = optional_text(args, "group");
    change(model, i, [&](Parameter &p) {
        if (formula) {
            p.formula = *formula;
            p.typed = typed_in(model);
        }
        if (kind)
            p.kind = *kind_named(*kind);
        if (group)
            p.group = *group;
    });
    settle(model, {model.parameters[i]->id});
    if (auto refused = check(model, *model.parameters[i]))
        return *refused;
    return result;
}

/** Gives a parameter another name, also in every formula that uses it (R-PRM-004 C1). */
Outcome rename_parameter(const Model &before, const json::Value &args) {
    const auto i = place(before, text(args, "parameter"));
    if (i == before.parameters.size())
        return Refusal{"`args.parameter` names no parameter in this document: " + text(args, "parameter")};
    Applied result{before, text(args, "name")};
    auto &model = result.model;
    if (auto problem = refused_name(model, result.name, model.parameters[i]->id))
        return Refusal{*problem};
    const auto old = model.parameters[i]->name;
    change(model, i, [&](Parameter &p) { p.name = result.name; });
    auto changed = rewrite(model, old, result.name);
    changed.push_back(model.parameters[i]->id);
    settle(model, changed);
    return result;
}

/** Deletes a parameter; one in use only with what takes its place (R-PRM-004 C2 to C6). */
Outcome delete_parameter(const Model &before, const json::Value &args) {
    const auto i = place(before, text(args, "parameter"));
    if (i == before.parameters.size())
        return Refusal{"`args.parameter` names no parameter in this document: " + text(args, "parameter")};
    const auto &gone = *before.parameters[i];
    Applied result{before, gone.name};
    auto &model = result.model;
    const auto used = uses(model, gone.name);
    const auto *replacement = args.member("replacement");
    if (!used.empty() && !replacement)
        return Refusal{gone.name + " is used in " + std::to_string(used.size()) + (used.size() == 1 ? " place" : " places")};
    // The texts that can take its place. The second is for a plain number that some formula takes as a length in other
    // units than those the formula was typed in.
    std::vector<std::string> texts;
    const bool by_value = replacement && !replacement->member("parameter");
    if (by_value) {
        const auto *value = std::get_if<Quantity>(&gone.value);
        if (!value)
            return Refusal{gone.name + " has no value to put in its place"};
        texts.push_back(as_formula(*value));
        if (value->kind == Kind::number)
            texts.push_back(as_formula({Kind::length, value->value * value->unit}));
    } else if (replacement) {
        const auto j = place(model, text(*replacement, "parameter"));
        if (j == model.parameters.size() || j == i)
            return Refusal{"`args.replacement.parameter` names no other parameter: " + text(*replacement, "parameter")};
        const auto &other = *model.parameters[j];
        if (other.kind != gone.kind)
            return Refusal{gone.name + " is " + std::string(spoken(gone.kind)) + ", but " + other.name + " is " +
                           std::string(spoken(other.kind))};
        texts.push_back(other.name);
    }
    const auto values = all_values(before, gone.id);
    model.parameters.erase(model.parameters.begin() + static_cast<std::ptrdiff_t>(i));
    if (used.empty())
        return result;
    for (const auto &with : texts) {
        Model tried = model;
        auto changed = rewrite(tried, gone.name, with);
        for (const auto &id : changed)
            if (const auto circle = loop_from(tried, tried.parameters[place(tried, id)]->name))
                return Refusal{loop_text(*circle)};
        if (!by_value) // settings that use it now take its value
            changed.push_back(named(tried, with)->id);
        settle(tried, changed);
        if (by_value && !same(values, all_values(tried)))
            continue;
        model = std::move(tried);
        return result;
    }
    return Refusal{gone.name + " cannot be replaced by its value here, because it counts as a plain number in one place and as a "
                               "length in another"};
}

} // namespace

std::vector<Command> commands() {
    return {{"add_parameter", &add_parameter},
            {"edit_parameter", &edit_parameter},
            {"rename_parameter", &rename_parameter},
            {"delete_parameter", &delete_parameter}};
}

std::optional<Refusal> take_formulas(Model &model, Feature &feature, const json::Value &args,
                                     std::initializer_list<std::string_view> fields) {
    for (const auto field : fields) {
        const auto *value = args.member(field);
        if (!value)
            continue;
        const std::string name(field);
        const auto *formula = value->as<std::string>();
        if (!formula) {
            feature.formulas.erase(name);
            continue;
        }
        const json::Value kept{json::Object{{"formula", {*formula}}, {"typed", {std::string(typed_in(model) == Units::mm ? "mm" : "in")}}}};
        if (const auto names = names_in(*formula); names.size() == 1 && is_single_name(*formula))
            if (const auto *used = named(model, names.front()); used && used->kind == Kind::number) {
                // It is a length from now on (R-PRM-002 C5), unless a formula needs it as a number, where it counts in the
                // units it was typed in anyway.
                Model tried = model;
                change(tried, place(tried, used->id), [](Parameter &p) { p.kind = Kind::length; });
                settle(tried, {used->id});
                if (none_lost(model, tried))
                    model = std::move(tried);
            }
        const auto result = field_value(model, kept, Kind::length);
        if (const auto *problem = std::get_if<Problem>(&result))
            return Refusal{"`args." + name + "`: " + problem->reason};
        const auto length = std::get<Quantity>(result).value;
        if (!(length > SHORTEST && length <= LONGEST))
            return Refusal{"`args." + name + "` must be more than 0.001 mm and at most 1 km"};
        feature.params[name] = json::Value{length};
        feature.formulas[name] = kept;
    }
    return std::nullopt;
}

} // namespace core::params
