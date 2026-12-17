#include "core/params/reuse.h"

#include "core/params/sizes.h"
#include "core/params/views.h"
#include "core/sketch/commands.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <memory>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

/** A field that is to get a parameter. */
struct Field {
    std::string feature, field, part;
    Kind kind;
    double size; ///< In mm or degrees.
};

/** The feature with an ID and its part; null when there is none. */
std::pair<const Feature *, const Part *> find(const Model &model, std::string_view id) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == id)
                return {feature.get(), part.get()};
    return {nullptr, nullptr};
}

/** The fields that `args.places` names. */
std::variant<std::vector<Field>, Refusal> fields_of(const Model &model, const json::Value &args) {
    std::vector<Field> fields;
    for (const auto &place : *args.member("places")->as<json::Array>()) {
        const auto &id = text_of(place, "feature"), &field = text_of(place, "field");
        const auto [feature, part] = find(model, id);
        if (!feature)
            return Refusal{"`args.places` names no feature in this document: " + id};
        const auto size = size_of(*feature, field);
        if (!size)
            return Refusal{feature->name + " has no size there that a parameter can give"};
        fields.push_back({id, field, part->id, Kinds(*feature).of(field), *size});
    }
    if (fields.empty())
        return Refusal{"`args.places` names no size"};
    return fields;
}

/** The text that gives a field its size now, with the units its plain numbers count in. */
std::pair<std::string, Units> text_now(const Model &model, const Field &field) {
    const auto &formulas = find(model, field.feature).first->formulas;
    if (const auto found = formulas.find(field.field); found != formulas.end()) {
        const auto *typed = optional_text(found->second, "typed");
        return {formula_text(found->second), typed && *typed == "in" ? Units::inch_fractions : Units::mm};
    }
    const auto units = typed_in(model);
    return {written_size(model, {field.kind, field.size}), units};
}

/** Where the new parameter belongs: in the project, or in the part when its formula uses what only that has. */
std::variant<std::string, Refusal> home(const Model &model, const std::string &formula, const std::vector<Field> &fields) {
    const Names names(model);
    const auto &part = fields.front().part;
    for (const auto &name : names_in(formula)) {
        if (names.meaning(name, part) == names.meaning(name, PROJECT))
            continue;
        if (std::any_of(fields.begin(), fields.end(), [&](const Field &field) { return field.part != part; }))
            return Refusal{name + " belongs to the part " + names.part_name(part) + ", so one parameter can't give sizes of other parts too"};
        return part;
    }
    return std::string(PROJECT);
}

/** Why one parameter can't give all these sizes; nothing when it can. */
std::optional<std::string> unequal(const Model &model, const std::vector<Field> &fields) {
    const auto &first = fields.front();
    for (const auto &field : fields) {
        if (field.kind != first.kind)
            return "Lengths and angles can't share one parameter";
        // 1e-6 rad is what two angles may differ by (R-PRM-007 C6).
        if (std::abs(field.size - first.size) > (field.kind == Kind::angle ? 1e-6 * 180 / std::numbers::pi : 1e-6)) {
            return "These sizes aren't equal: " + written_size(model, {first.kind, first.size}) + " and " + written_size(model, {field.kind, field.size});
        }
    }
    return std::nullopt;
}

} // namespace

json::Value read_shared_size(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto found = fields_of(*model, args);
    const auto *refused = std::get_if<Refusal>(&found);
    const auto why = refused ? std::optional(refused->reason) : unequal(*model, std::get<std::vector<Field>>(found));
    return why ? json::Value{json::Object{{"problem", {*why}}}} : json::Value{json::Object{}};
}

Outcome use_parameter(const Model &before, const json::Value &args) {
    const auto found = fields_of(before, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto &fields = std::get<std::vector<Field>>(found);
    const auto &first = fields.front();
    if (auto why = unequal(before, fields))
        return Refusal{std::move(*why)};
    Applied result{before, {}};
    auto &model = result.model;
    std::string id;
    const auto *name = optional_text(args, "name"), *existing = optional_text(args, "parameter");
    if ((name != nullptr) == (existing != nullptr))
        return Refusal{"`args` needs either the name of a new parameter or the ID of one that exists"};
    if (name) {
        Parameter parameter;
        parameter.name = *name;
        std::tie(parameter.formula, parameter.typed) = text_now(before, first);
        parameter.kind = first.kind;
        auto scope = home(before, parameter.formula, fields);
        if (auto *refused = std::get_if<Refusal>(&scope))
            return std::move(*refused);
        parameter.scope = std::get<std::string>(scope);
        if (auto problem = refused_name(model, *name, parameter.scope))
            return Refusal{*problem};
        id = insert(model, std::move(parameter));
        settle(model, {id});
    } else {
        id = *existing;
        if (place(model, id) == model.parameters.size())
            return Refusal{"`args.parameter` names no parameter in this document: " + id};
    }
    result.name = model.parameters[place(model, id)]->name;
    for (const auto &field : fields) {
        const Names names(model);
        const auto *parameter = names.parameter(id);
        const auto written = names.written(*parameter, field.part);
        if (names.meaning(written, field.part) != id)
            return Refusal{parameter->name + " can't be used in the part " + names.part_name(field.part)};
        auto taken = take(model, field.part, written, field.kind);
        if (const auto *refused = std::get_if<Refusal>(&taken))
            return Refusal{result.name + (refused->reason.starts_with("must be") ? " " : ": ") + refused->reason};
        change_features(model, [&](const Part &, const Feature &feature) -> std::optional<Feature> {
            if (feature.id != field.feature)
                return std::nullopt;
            Feature copy = feature;
            copy.formulas[field.field] = std::move(std::get<Taken>(taken).kept);
            return copy;
        });
    }
    if (const auto circle = loop_from(model, id))
        return Refusal{loop_text(*circle)};
    if (const auto places = lost(before, model); !places.empty())
        return Refusal{result.name + " would be used in " + in_short(places) + ", which would have no value then"};
    settle(model, {id});
    if (existing) { // a drawing that can't have that size stays as it is
        std::set<std::string> sketches;
        for (const auto &field : fields)
            if (find(model, field.feature).first->type == "sketch")
                sketches.insert(field.feature);
        for (const auto &one : sketches) {
            const auto was = sketch_commands::read(before, one), is = sketch_commands::read(model, one);
            if (std::holds_alternative<sketch::Sketch>(was) && std::holds_alternative<sketch::Sketch>(is) &&
                sketch::unmet(std::get<sketch::Sketch>(was)).empty() && !sketch::unmet(std::get<sketch::Sketch>(is)).empty())
                return Refusal{find(model, one).first->name + " can't have the size that " + result.name + " gives"};
        }
    }
    return result;
}

Outcome arrange_parameters(const Model &before, const json::Value &args) {
    std::set<std::string> ids;
    std::string scope;
    Applied result{before, {}};
    auto &all = result.model.parameters;
    for (const auto &value : *args.member("parameters")->as<json::Array>()) {
        const auto &id = *value.as<std::string>();
        if (auto reason = locked(before, id))
            return Refusal{*reason};
        const auto i = place(before, id);
        if (i == all.size())
            return Refusal{"`args.parameters` names no parameter in this document: " + id};
        if (!ids.empty() && before.parameters[i]->scope != scope)
            return Refusal{"`args.parameters` must all be in the project or in the same part"};
        if (ids.empty()) {
            scope = before.parameters[i]->scope;
            result.name = before.parameters[i]->name;
        }
        ids.insert(id);
    }
    if (ids.empty())
        return Refusal{"`args.parameters` names no parameter"};
    const auto *group = optional_text(args, "group"), *next = optional_text(args, "before");
    if (group)
        for (std::size_t i = 0; i < all.size(); ++i)
            if (ids.contains(all[i]->id))
                change(result.model, i, [&](Parameter &parameter) { parameter.group = *group; });
    if (!next)
        return result;
    if (ids.contains(*next))
        return Refusal{"`args.before` is one of those that move"};
    const auto moves = [&](const auto &parameter) { return ids.contains(parameter->id); };
    std::vector<std::shared_ptr<const Parameter>> moved;
    std::copy_if(all.begin(), all.end(), std::back_inserter(moved), moves);
    std::erase_if(all, moves);
    auto at = all.end();
    if (!next->empty()) {
        at = std::find_if(all.begin(), all.end(), [&](const auto &parameter) { return parameter->id == *next && parameter->scope == scope; });
        if (at == all.end())
            return Refusal{"`args.before` names no parameter beside those: " + *next};
    }
    all.insert(at, moved.begin(), moved.end());
    return result;
}

} // namespace core::params
