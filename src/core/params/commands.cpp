#include "core/params/commands.h"

#include "core/params/conditions.h"
#include "core/params/edits.h"
#include "core/params/reuse.h"
#include "core/params/sets.h"
#include "core/params/sizes.h"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

/** Finds the parameter that `args.parameter` names, or says why a command cannot change it. */
std::variant<std::size_t, Refusal> wanted(const Model &model, const json::Value &args) {
    const auto &id = text_of(args, "parameter");
    if (auto reason = locked(model, id))
        return Refusal{*reason};
    const auto i = place(model, id);
    if (i == model.parameters.size())
        return Refusal{"`args.parameter` names no parameter in this document: " + id};
    return i;
}

/** The scope that `args.part` names, the project when it is missing; refused when there is no such part. */
std::variant<std::string, Refusal> scope_of(const Model &model, const json::Value &args) {
    const auto *part = optional_text(args, "part");
    if (part && !part_of(model, *part))
        return Refusal{"`args.part` names no part in this document: " + *part};
    return part ? *part : std::string(PROJECT);
}

/** The refusal of a change after which formulas would mean something else. */
std::optional<Refusal> check_meanings(const Model &before, const Model &after, const std::string &name,
                                      const std::map<std::string, std::string> &became = {}) {
    const auto wrong = misread(before, after, became);
    if (wrong.empty())
        return std::nullopt;
    return Refusal{name + " would stand for something else in " + in_short(wrong)};
}

/** Why the project could not read a parameter that a part exposes, by the name of the part. */
std::optional<std::string> refused_setting(const Model &model, const Parameter &parameter) {
    const Names names(model);
    const auto part = names.part_name(parameter.scope);
    if (name_problem(part) || part == "printer" || part == "stock")
        return "A part with settings needs a name that a formula can use, such as rail, not " + part;
    if (names.meaning(names.written(parameter, PROJECT), PROJECT) != parameter.id)
        return "Another part called " + part + " has a setting called " + parameter.name;
    return std::nullopt;
}

/** Adds a parameter at the end, or at the end of its group, in the project or a part. */
Outcome add_parameter(const Model &before, const json::Value &args) {
    const auto scope = scope_of(before, args);
    if (const auto *refused = std::get_if<Refusal>(&scope))
        return *refused;
    Applied result{before, text_of(args, "name")};
    auto &model = result.model;
    Parameter parameter;
    parameter.name = result.name;
    parameter.formula = text_of(args, "formula");
    parameter.typed = typed_in(model);
    parameter.scope = std::get<std::string>(scope);
    if (auto problem = refused_name(model, result.name, parameter.scope))
        return Refusal{*problem};
    const auto *exposed = args.member("exposed");
    parameter.exposed = exposed && *exposed->as<bool>();
    if (parameter.exposed && parameter.scope == PROJECT)
        return Refusal{"`args.exposed` is for a parameter of a part"};
    if (const auto *group = optional_text(args, "group"))
        parameter.group = *group;
    if (const auto *kind = optional_text(args, "kind")) {
        parameter.kind = *kind_named(*kind);
    } else { // the kind of what it comes to
        auto value = evaluate(parameter.formula, parameter.typed, lookup(model, formula_scope(parameter)));
        if (const auto *quantity = std::get_if<Quantity>(&value))
            parameter.kind = quantity->kind;
    }
    const auto id = insert(model, std::move(parameter));
    settle(model, {id});
    const auto &added = *model.parameters[place(model, id)];
    if (auto refused = check(model, added))
        return *refused;
    if (added.exposed)
        if (auto problem = refused_setting(model, added))
            return Refusal{*problem};
    // From now on the part uses its own in the place of the project's of the same name.
    if (const auto places = lost(before, model); !places.empty())
        return Refusal{result.name + " would be used in " + in_short(places) + ", which would have no value then"};
    return result;
}

/** Gives a parameter another formula, kind or group; refused when it would have no value (R-PRM-001 C8). */
Outcome edit_parameter(const Model &before, const json::Value &args) {
    const auto found = wanted(before, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto i = std::get<std::size_t>(found);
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
    const auto found = wanted(before, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto i = std::get<std::size_t>(found);
    Applied result{before, text_of(args, "name")};
    auto &model = result.model;
    const auto id = model.parameters[i]->id;
    if (auto problem = refused_name(model, result.name, model.parameters[i]->scope, id))
        return Refusal{*problem};
    change(model, i, [&](Parameter &p) { p.name = result.name; });
    auto changed = follow_names(before, model, {id});
    if (auto refused = check_meanings(before, model, result.name))
        return *refused;
    changed.push_back(id);
    settle(model, changed);
    return result;
}

/** Deletes a parameter; one in use only with what takes its place (R-PRM-004 C2 to C6). */
Outcome delete_parameter(const Model &before, const json::Value &args) {
    const auto found = wanted(before, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto i = std::get<std::size_t>(found);
    const auto &gone = *before.parameters[i];
    Applied result{before, gone.name};
    auto &model = result.model;
    const auto used = uses(model, gone.id);
    const auto *replacement = args.member("replacement");
    if (!used.empty() && !replacement)
        return Refusal{gone.name + " is used in " + std::to_string(used.size()) + (used.size() == 1 ? " place" : " places")};
    // The texts that can take its place. The second is for a plain number that some formula takes as a length in other
    // units than those the formula was typed in.
    std::vector<std::string> texts;
    const Parameter *other = nullptr;
    if (replacement && !replacement->member("parameter")) {
        const auto *value = std::get_if<Quantity>(&gone.value);
        if (!value)
            return Refusal{gone.name + " has no value to put in its place"};
        texts.push_back(as_formula(*value));
        if (value->kind == Kind::number)
            texts.push_back(as_formula({Kind::length, value->value * value->unit}));
    } else if (replacement) {
        const auto j = place(model, text_of(*replacement, "parameter"));
        if (j == model.parameters.size() || j == i)
            return Refusal{"`args.replacement.parameter` names no other parameter: " + text_of(*replacement, "parameter")};
        other = before.parameters[j].get();
        if (other->kind != gone.kind)
            return Refusal{gone.name + " is " + std::string(spoken(gone.kind)) + ", but " + other->name + " is " +
                           std::string(spoken(other->kind))};
        texts.emplace_back();
    }
    const Names names(before);
    const auto values = all_values(before, gone.id);
    model.parameters.erase(model.parameters.begin() + static_cast<std::ptrdiff_t>(i));
    replace_conditions(model, gone, other);
    if (used.empty())
        return result;
    for (const auto &value : texts) {
        Model tried = model;
        auto changed = rewrite(tried, names, [&](const std::string &id, std::string_view scope) {
            return id == gone.id ? std::optional(other ? names.written(*other, scope) : value) : std::nullopt;
        });
        if (const auto places = misread(before, tried, {{gone.id, other ? other->id : ""}}); !places.empty())
            return Refusal{other ? other->name + " cannot be used in " + in_short(places)
                                 : gone.name + " would stand for something else in " + in_short(places)};
        for (const auto &id : changed)
            if (const auto circle = loop_from(tried, id))
                return Refusal{loop_text(*circle)};
        if (other) // settings that use it now take its value
            changed.push_back(other->id);
        settle(tried, changed);
        if (!other && !same(values, all_values(tried)))
            continue;
        model = std::move(tried);
        return result;
    }
    return Refusal{gone.name + " cannot be replaced by its value here, because it counts as a plain number in one place and as a "
                               "length in another"};
}

/** Moves a parameter to a part, or to the project, when every formula keeps what it uses (R-PRM-009 C6). */
Outcome move_parameter(const Model &before, const json::Value &args) {
    const auto found = wanted(before, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto target = scope_of(before, args);
    if (const auto *refused = std::get_if<Refusal>(&target))
        return *refused;
    const auto i = std::get<std::size_t>(found);
    const auto &old = *before.parameters[i];
    const auto &scope = std::get<std::string>(target);
    const auto *part = part_of(before, scope);
    const auto where = part ? "the part " + part->name : std::string("the project");
    if (old.scope == scope)
        return Refusal{old.name + " is in " + where + " already"};
    if (const auto *other = named(before, old.name, true, scope))
        return Refusal{(part ? "The part " + part->name : std::string("The project")) + " has a parameter called " + other->name + " already"};
    Applied result{before, old.name};
    auto &model = result.model;
    change(model, i, [&](Parameter &p) {
        p.scope = scope;
        p.exposed = false;
    });
    const Names names(before);
    // What its own formula would lose or take for something else.
    for (const auto &name : names_in(old.formula)) {
        const auto id = names.meaning(name, formula_scope(old));
        if (id.empty() || Names(model).meaning(name, scope) == id)
            continue;
        const auto *needed = names.parameter(id);
        return Refusal{old.name + " uses " + name + (needed && needed->scope != PROJECT && !needed->exposed
                                                         ? " of the part " + names.part_name(needed->scope) + ". Move that to the project first."
                                                         : ", which is something else in " + where)};
    }
    if (scope != PROJECT)
        for (const auto &use : uses(before, old.id))
            if (use.field == "condition" && use.part != scope) // a condition sees the project and its own part
                return Refusal{old.name + " is the condition of " + use.name + ". It can be moved when it is used only in " + where + "."};
    auto changed = follow_names(before, model, {old.id});
    if (const auto places = misread(before, model); !places.empty())
        return Refusal{old.name + " is used in " + in_short(places) + ", which would lose " + (places.size() == 1 ? "its" : "their") +
                       " value. It can be moved when it is used only in " + where + "."};
    changed.push_back(old.id);
    settle(model, changed);
    return result;
}

/** Chooses the printer whose values formulas read as `printer.slip`, or none (R-PRM-010 C1, C4). */
Outcome set_printer(const Model &before, const json::Value &args) {
    Applied result{before, "Printer"};
    const auto *printer = args.member("printer");
    result.model.printer = printer ? read_source(*printer) : nullptr;
    settle(result.model, {"printer"});
    return result;
}

/** Chooses the stock of a part, whose values its formulas read as `stock.thickness`, or none (R-PRM-010 C2, C4). */
Outcome set_stock(const Model &before, const json::Value &args) {
    const auto scope = scope_of(before, args);
    if (const auto *refused = std::get_if<Refusal>(&scope))
        return *refused;
    const auto &id = std::get<std::string>(scope);
    Applied result{before, "Stock"};
    for (auto &part : result.model.parts)
        if (part->id == id) {
            Part copy = *part;
            const auto *stock = args.member("stock");
            copy.stock = stock ? read_source(*stock) : nullptr;
            part = std::make_shared<const Part>(std::move(copy));
        }
    settle(result.model, {id + ".stock"});
    return result;
}

/** Adds the parameters without a value to a list: why they have none can name a part that is called otherwise now. */
std::vector<std::string> with_unsolved(const Model &model, std::vector<std::string> ids) {
    for (const auto &parameter : model.parameters)
        if (std::holds_alternative<Problem>(parameter->value))
            ids.push_back(parameter->id);
    return ids;
}

} // namespace

std::variant<Begun, Refusal> begin(const Model &before, const json::Value &args) {
    Begun begun{before, args};
    const auto *create = args.member("create");
    if (!create)
        return begun;
    for (const auto &wish : *create->as<json::Array>()) {
        auto made = add_parameter(begun.model, wish);
        if (auto *refused = std::get_if<Refusal>(&made))
            return std::move(*refused);
        begun.model = std::move(std::get<Applied>(made).model);
    }
    auto rest = *args.as<json::Object>();
    rest.erase("create");
    begun.args = json::Value{std::move(rest)};
    return begun;
}

std::vector<Command> commands() {
    return {{"add_parameter", &add_parameter},
            {"edit_parameter", &edit_parameter},
            {"rename_parameter", &rename_parameter},
            {"delete_parameter", &delete_parameter},
            {"move_parameter", &move_parameter},
            {"set_printer", &set_printer},
            {"set_stock", &set_stock},
            {"paste_parameters", &paste_parameters},
            {"use_parameter", &use_parameter},
            {"arrange_parameters", &arrange_parameters},
            condition_commands().front()};
}

std::optional<Refusal> rename_part(const Model &before, Model &model, const std::string &part) {
    std::vector<std::string> settings;
    for (const auto &parameter : before.parameters)
        if (parameter->scope == part && parameter->exposed)
            settings.push_back(parameter->id);
    auto changed = follow_names(before, model, settings);
    if (const auto places = misread(before, model); !places.empty())
        return Refusal{"The settings of the part " + Names(before).part_name(part) + " are used in " + in_short(places) +
                       ". It needs a name that a formula can use and that no other part with such a setting has, such as rail."};
    settle(model, with_unsolved(model, std::move(changed)));
    return std::nullopt;
}

std::optional<Refusal> delete_part(const Model &before, Model &model, const std::string &part) {
    std::erase_if(model.parameters, [&](const auto &parameter) { return parameter->scope == part; });
    if (const auto places = misread(before, model); !places.empty())
        return Refusal{Names(before).part_name(part) + " has settings that are used in " + in_short(places) + ". Change " +
                       (places.size() == 1 ? "that formula" : "those formulas") + " first."};
    settle(model, with_unsolved(model, {}));
    return std::nullopt;
}

std::optional<Refusal> take_formulas(Model &model, std::string_view part, Feature &feature, const json::Value &args,
                                     const std::vector<std::string> &fields, const std::vector<std::string> &either_way) {
    for (const auto &field : fields) {
        const auto *value = args.member(field);
        if (!value)
            continue;
        const std::string &name = field;
        const auto *formula = value->as<std::string>();
        if (!formula) {
            feature.formulas.erase(name);
            continue;
        }
        auto taken = take(model, part, *formula, Kind::length,
                          std::find(either_way.begin(), either_way.end(), field) != either_way.end());
        if (const auto *refused = std::get_if<Refusal>(&taken))
            return Refusal{"`args." + name + "`" + (refused->reason.starts_with("must be") ? " " : ": ") + refused->reason};
        auto &[kept, length] = std::get<Taken>(taken);
        feature.params[name] = json::Value{length};
        feature.formulas[name] = std::move(kept);
    }
    return std::nullopt;
}

std::optional<Refusal> take_numbers(const Model &model, std::string_view part, Feature &feature, const json::Value &args,
                                    const std::vector<std::string> &fields) {
    for (const auto &field : fields) {
        const auto *value = args.member(field);
        if (!value)
            continue;
        const auto *formula = value->as<std::string>();
        if (!formula) {
            feature.formulas.erase(field);
            continue;
        }
        json::Value kept{json::Object{{"formula", {*formula}}, {"typed", {std::string("mm")}}}};
        const auto result = field_value(Names(model), part, kept, Kind::number);
        if (const auto *problem = std::get_if<Problem>(&result))
            return Refusal{"`args." + field + "`: " + problem->reason};
        feature.params[field] = json::Value{std::get<Quantity>(result).value};
        feature.formulas[field] = std::move(kept);
    }
    return std::nullopt;
}

} // namespace core::params
