#include "core/params/sets.h"

#include "core/params/edits.h"
#include "core/params/views.h"
#include "core/schema.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

constexpr const char *NOT_A_SET = "This isn't a set of parameters";

/** A parameter as a set has it. */
struct Item {
    std::string name, formula;
    Kind kind = Kind::number;
    Units typed = Units::mm;
};

/** A set of parameters as its text has it. */
struct Set {
    std::string name;
    std::vector<Item> items;
    std::vector<Item> needs; ///< What the formulas use besides, as plain values. Their names may be such as `printer.slip`.
};

/** What happens to one item of a set. */
enum class Take { add, same, mine, theirs, renamed };

/** One item of a set that meets a project. */
struct Row {
    Item item;
    std::optional<Quantity> value; ///< In the project that it came from.
    const Parameter *mine = nullptr;
    Take take = Take::add;
    std::string suggestion; ///< Another name, for one that is there already.
    std::string called;     ///< In the project, when all is done.
};

/** A set that meets a project. */
struct Plan {
    Set set;
    std::vector<Row> rows;
    std::vector<Item> added;                      ///< Values that the set needs and the project does not have.
    std::map<std::string, std::string> renamed;   ///< What the names in the formulas of the set become.
    std::map<std::string, Quantity> written_out;  ///< Values from outside that the project cannot give, put into the formulas.
    std::vector<std::string> used;                ///< Names of the project's own that the set uses.
    std::optional<std::string> problem;
};

/** Small letters; names are equal in any capitals. */
std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c; });
    return text;
}

bool is_outside(const std::string &name) { return name.find('.') != std::string::npos; }

/** A value as one number, or `yes` or `no`, in the units that its plain numbers count in. */
Item plain(const std::string &name, const Quantity &value, Units typed) {
    Item result{name, value.value != 0 ? "yes" : "no", value.kind, typed};
    if (value.kind != Kind::yes_no) {
        char digits[64];
        std::snprintf(digits, sizeof digits, "%.15g", value.kind == Kind::length ? value.value / unit_of(typed) : value.value);
        result.formula = digits;
    }
    return result;
}

json::Value to_json(const std::vector<Item> &items) {
    json::Array result;
    for (const auto &item : items)
        result.push_back({json::Object{{"name", {item.name}},
                                       {"formula", {item.formula}},
                                       {"kind", {std::string(name_of(item.kind))}},
                                       {"typed", {std::string(item.typed == Units::mm ? "mm" : "in")}}}});
    return {std::move(result)};
}

std::vector<Item> items_from(const json::Value &list) {
    std::vector<Item> result;
    for (const auto &item : *list.as<json::Array>())
        result.push_back({text_of(item, "name"), text_of(item, "formula"), *kind_named(text_of(item, "kind")),
                          text_of(item, "typed") == "mm" ? Units::mm : Units::inch_fractions});
    return result;
}

/** Puts an item into a model as a parameter of the project. */
std::string put(Model &model, const Item &item, const std::string &group) {
    return insert(model, {"", item.name, item.formula, item.kind, item.typed, std::string(PROJECT), group});
}

/** What an item that is one value is worth. */
std::optional<Quantity> worth(const Item &item) {
    auto result = evaluate(item.formula, item.typed, [](std::string_view) { return std::nullopt; });
    if (const auto *quantity = std::get_if<Quantity>(&result))
        result = as_kind(*quantity, item.kind);
    const auto *quantity = std::get_if<Quantity>(&result);
    return quantity ? std::optional(*quantity) : std::nullopt;
}

/** Reads the text of a set; nothing for any other text, also one that was cut off. */
std::optional<Set> read(const std::string &text) {
    const auto value = json::parse(text);
    if (!value || schema::check(*value, *schema::definition("parameter_set")))
        return std::nullopt;
    Set set{text_of(*value, "name"), items_from(*value->member("parameters")), items_from(*value->member("needs"))};
    std::set<std::string> seen;
    for (const auto &item : set.items)
        if (name_problem(item.name) || !seen.insert(lower(item.name)).second)
            return std::nullopt;
    for (const auto &need : set.needs)
        if ((!is_outside(need.name) && name_problem(need.name)) || !seen.insert(lower(need.name)).second || !worth(need))
            return std::nullopt;
    return set;
}

/** What the items of a set are worth by themselves, as in the project that they came from. */
std::vector<std::optional<Quantity>> values_of(const Set &set) {
    std::map<std::string, std::string> outside;
    Model alone;
    for (const auto &need : set.needs)
        if (is_outside(need.name))
            outside.emplace(need.name, as_formula(*worth(need)));
        else
            put(alone, need, {});
    for (auto item : set.items) {
        item.formula = replace_names(item.formula, [&](const std::string &name) {
            const auto found = outside.find(name);
            return found == outside.end() ? std::nullopt : std::optional(found->second);
        });
        put(alone, item, {});
    }
    settle_all(alone);
    std::vector<std::optional<Quantity>> result;
    for (const auto &item : set.items) {
        const auto *value = std::get_if<Quantity>(&named(alone, item.name)->value);
        result.push_back(value ? std::optional(*value) : std::nullopt);
    }
    return result;
}

/** Whether a parameter of the project is worth the same as an item of a set, or has the same formula when that has no value. */
bool is_same(const Parameter &mine, const Row &row) {
    if (mine.kind != row.item.kind)
        return false;
    const auto *value = std::get_if<Quantity>(&mine.value);
    if (!value || !row.value)
        return !value && !row.value && mine.formula == row.item.formula;
    return std::abs(value->value - row.value->value) <= 1e-9 * std::max(1.0, std::abs(value->value));
}

/** Looks which items are there already, and what the arguments choose for those. */
void choose(const Model &model, const json::Value &args, Plan &plan) {
    const auto values = values_of(plan.set);
    const auto *choices = args.member("choices");
    std::set<std::string> taken;
    for (const auto &parameter : model.parameters)
        if (parameter->scope == PROJECT)
            taken.insert(lower(parameter->name));
    auto avoid = taken; // a suggested name is none of these
    for (const auto *list : {&plan.set.items, &plan.set.needs})
        for (const auto &item : *list)
            avoid.insert(lower(item.name));
    for (std::size_t i = 0; i < plan.set.items.size(); ++i) {
        Row row;
        row.item = plan.set.items[i];
        row.value = values[i];
        row.called = row.item.name;
        row.mine = named(model, row.item.name, true);
        if (!row.mine) {
            plan.rows.push_back(std::move(row));
            continue;
        }
        for (int number = 2; row.suggestion.empty(); ++number)
            if (auto name = row.item.name + "_" + std::to_string(number); avoid.insert(lower(name)).second)
                row.suggestion = std::move(name);
        row.take = is_same(*row.mine, row) ? Take::same : Take::mine;
        const auto *choice = choices ? choices->member(row.item.name) : nullptr;
        const auto take = choice ? text_of(*choice, "take") : "mine";
        if (row.take == Take::mine && take != "mine")
            row.take = take == "theirs" ? Take::theirs : Take::renamed;
        row.called = row.mine->name;
        if (row.take == Take::renamed) {
            const auto *name = optional_text(*choice, "name");
            row.called = name ? *name : row.suggestion;
        }
        plan.rows.push_back(std::move(row));
    }
    for (const auto &row : plan.rows) {
        plan.renamed.emplace(row.item.name, row.called);
        if (row.take != Take::renamed || plan.problem)
            continue;
        plan.problem = name_problem(row.called);
        if (!plan.problem && taken.contains(lower(row.called)))
            plan.problem = "There is already a parameter called " + row.called;
    }
}

/** Finds what the items that come into the project use besides the set. */
void look_for_needs(const Model &model, Plan &plan) {
    const Names names(model);
    std::set<std::string> seen;
    for (const auto &row : plan.rows) {
        if (row.take == Take::same || row.take == Take::mine)
            continue;
        for (const auto &name : names_in(row.item.formula)) {
            if (plan.renamed.contains(name) || !seen.insert(name).second)
                continue;
            if (is_outside(name)) {
                if (const auto here = names.value(name, PROJECT); here && std::holds_alternative<Quantity>(*here)) {
                    plan.used.push_back(name);
                    continue;
                }
            } else if (const auto *mine = named(model, name, true)) {
                plan.renamed.emplace(name, mine->name);
                plan.used.push_back(mine->name);
                continue;
            }
            const auto need = std::find_if(plan.set.needs.begin(), plan.set.needs.end(), [&](const Item &one) { return one.name == name; });
            if (need == plan.set.needs.end()) {
                if (!plan.problem)
                    plan.problem = row.item.name + " uses " + name + ", which is in neither the set nor this project";
            } else if (is_outside(name)) {
                plan.written_out.emplace(name, *worth(*need));
            } else {
                plan.added.push_back(*need);
            }
        }
    }
    std::set<std::string> all;
    const auto twice = [&](const std::string &name) {
        if (!all.insert(lower(name)).second && !plan.problem)
            plan.problem = "Two parameters would be called " + name;
    };
    for (const auto &row : plan.rows)
        if (row.take == Take::add || row.take == Take::renamed)
            twice(row.called);
    for (const auto &need : plan.added)
        twice(need.name);
}

/** The sets that HackCAD brings (R-LIB-010 C4), by name. */
std::optional<std::string> builtin_set(const std::string &name) {
    if (name != "Gridfinity")
        return std::nullopt;
    json::Array items;
    for (const auto &[item, formula] : {std::pair("grid", "42 mm"), std::pair("unit_h", "7 mm"), std::pair("r_cell", "4 mm"), std::pair("base_h", "5 mm")})
        items.push_back({json::Object{{"name", {std::string(item)}}, {"formula", {std::string(formula)}}, {"kind", {std::string("length")}},
                                      {"typed", {std::string("mm")}}}});
    return json::write({json::Object{{"hackcadParameters", {1.0}}, {"name", {name}}, {"parameters", {std::move(items)}}, {"needs", {json::Array{}}}}});
}

/** Works out what a set does to a project, from its text or the name of a built-in one; nothing when the text is no set. */
std::optional<Plan> plan_of(const Model &model, const json::Value &args) {
    const auto *builtin = optional_text(args, "set");
    const auto text = builtin ? builtin_set(*builtin) : std::optional(text_of(args, "text"));
    auto set = text ? read(*text) : std::nullopt;
    if (!set)
        return std::nullopt;
    Plan plan{std::move(*set), {}, {}, {}, {}, {}, {}};
    choose(model, args, plan);
    look_for_needs(model, plan);
    return plan;
}

/** Puts the items of a plan into a project. */
Outcome carry_out(const Model &before, const json::Value &args, const Plan &plan) {
    if (plan.problem)
        return Refusal{*plan.problem};
    Applied result{before, plan.set.name};
    auto &model = result.model;
    const auto *group = optional_text(args, "group");
    const auto &heading = group ? *group : plan.set.name;
    std::vector<std::string> changed;
    for (const auto &row : plan.rows) {
        if (row.take == Take::same || row.take == Take::mine)
            continue;
        auto item = row.item;
        item.name = row.called;
        item.formula = replace_names(item.formula, [&](const std::string &name) -> std::optional<std::string> {
            if (const auto found = plan.renamed.find(name); found != plan.renamed.end())
                return found->second;
            const auto value = plan.written_out.find(name);
            return value == plan.written_out.end() ? std::nullopt : std::optional(as_formula(value->second));
        });
        if (row.take != Take::theirs) {
            changed.push_back(put(model, item, heading));
            continue;
        }
        change(model, place(model, row.mine->id), [&](Parameter &p) {
            p.formula = item.formula;
            p.kind = item.kind;
            p.typed = item.typed;
        });
        changed.push_back(row.mine->id);
    }
    if (changed.empty()) {
        const bool all_same = std::all_of(plan.rows.begin(), plan.rows.end(), [](const Row &row) { return row.take == Take::same; });
        return Refusal{all_same ? "You already have all of these" : "There is nothing to add, because you keep all of yours"};
    }
    for (const auto &need : plan.added)
        changed.push_back(put(model, need, heading));
    settle(model, changed);
    for (const auto &id : changed) {
        const auto &parameter = *model.parameters[place(model, id)];
        if (const auto refused = check(model, parameter))
            return Refusal{parameter.name + ": " + refused->reason};
    }
    if (const auto places = lost(before, model); !places.empty())
        return Refusal{in_short(places) + " would have no value then"};
    return result;
}

/** A value as people read it; empty when there is none. */
std::string said(const std::optional<Quantity> &value, const Display &display) { return value ? show(*value, display).text : std::string(); }

json::Value problem(const std::string &reason) { return {json::Object{{"problem", {reason}}}}; }

/** Why the parameters with these IDs cannot go into one text; otherwise the set. */
std::variant<Set, Refusal> collect(const Model &model, const std::set<std::string> &ids, const std::string &name) {
    Set set{name, {}, {}};
    const Names names(model);
    std::map<std::string, std::string> meant; // the ID of what each name stands for
    for (const auto &parameter : model.parameters)
        if (ids.contains(parameter->id)) {
            if (!meant.emplace(lower(parameter->name), parameter->id).second)
                return Refusal{"Two of these are called " + parameter->name + ". Copy them one after the other."};
            set.items.push_back({parameter->name, parameter->formula, parameter->kind, parameter->typed});
        }
    if (set.items.size() != ids.size())
        return Refusal{"`args.parameters` names something that is no parameter in this document"};
    const auto settings = model.units == Units::mm ? Units::mm : Units::inch_fractions;
    for (const auto &parameter : model.parameters) {
        if (!ids.contains(parameter->id))
            continue;
        const auto scope = formula_scope(*parameter);
        for (const auto &used : names_in(parameter->formula)) {
            const auto id = names.meaning(used, scope);
            const auto [found, is_new] = meant.emplace(lower(used), id);
            if (!is_new && found->second != id)
                return Refusal{parameter->name + " uses another " + used + " than the one that is copied. Copy them one after the other."};
            if (!is_new)
                continue;
            const auto value = names.value(used, scope);
            const auto *quantity = value ? std::get_if<Quantity>(&*value) : nullptr;
            const auto *from = names.parameter(id);
            if (!quantity && from && from->last)
                quantity = &*from->last;
            if (!quantity)
                return Refusal{parameter->name + " uses " + used + ", which has no value now"};
            set.needs.push_back(plain(used, *quantity, from ? from->typed : settings));
        }
    }
    return set;
}

} // namespace

json::Value read_set(const Session &session, const json::Value &args) {
    std::set<std::string> ids;
    for (const auto &id : *args.member("parameters")->as<json::Array>())
        ids.insert(*id.as<std::string>());
    if (ids.empty())
        return problem("There is nothing to copy");
    const auto set = collect(*session.document().snapshot(), ids, text_of(args, "name"));
    if (const auto *refused = std::get_if<Refusal>(&set))
        return problem(refused->reason);
    const auto &found = std::get<Set>(set);
    return {json::Object{{"text", {json::write_lines({json::Object{{"hackcadParameters", {1.0}},
                                                                   {"name", {found.name}},
                                                                   {"parameters", to_json(found.items)},
                                                                   {"needs", to_json(found.needs)}}})}}}};
}

json::Value read_paste(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto display = display_of(*model);
    const auto plan = plan_of(*model, args);
    if (!plan)
        return problem(NOT_A_SET);
    json::Array rows, added, written_out, used;
    for (const auto &row : plan->rows) {
        constexpr const char *STATES[] = {"new", "same", "clash", "clash", "clash"};
        json::Object shown{{"name", {row.item.name}},
                           {"state", {std::string(STATES[static_cast<std::size_t>(row.take)])}},
                           {"shown", {said(row.value, display)}}};
        if (row.mine) {
            const auto *value = std::get_if<Quantity>(&row.mine->value);
            shown.emplace("mine", json::Value{said(value ? std::optional(*value) : std::nullopt, display)});
            shown.emplace("suggestion", json::Value{row.suggestion});
        }
        rows.push_back({std::move(shown)});
    }
    const auto value = [&](const std::string &name, const std::optional<Quantity> &quantity) {
        return json::Value{json::Object{{"name", {name}},
                                        {"kind", {std::string(name_of(quantity->kind))}},
                                        {"shown", {said(quantity, display)}}}};
    };
    for (const auto &need : plan->added)
        added.push_back(value(need.name, worth(need)));
    for (const auto &[name, quantity] : plan->written_out)
        written_out.push_back(value(name, quantity));
    for (const auto &name : plan->used)
        used.push_back({name});
    json::Object result{{"name", {plan->set.name}},      {"rows", {std::move(rows)}}, {"added", {std::move(added)}},
                        {"writtenOut", {std::move(written_out)}}, {"used", {std::move(used)}}};
    if (const auto outcome = carry_out(*model, args, *plan); const auto *refused = std::get_if<Refusal>(&outcome))
        result.emplace("problem", json::Value{refused->reason});
    return {std::move(result)};
}

std::variant<Applied, Refusal> paste_parameters(const Model &before, const json::Value &args) {
    const auto plan = plan_of(before, args);
    return plan ? carry_out(before, args, *plan) : Refusal{NOT_A_SET};
}

} // namespace core::params
