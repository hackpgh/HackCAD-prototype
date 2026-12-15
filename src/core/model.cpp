#include "core/model.h"

#include "core/params/parameters.h"
#include "core/schema.h"

#include <algorithm>
#include <initializer_list>
#include <set>

namespace core {
namespace {

/** An entity and the part or feature it stands for. */
struct Item {
    Entity entity;
    const Part *part = nullptr;
    const Feature *feature = nullptr;
};

/** All parts and features, each part before its features. */
std::vector<Item> items(const Model &model) {
    std::vector<Item> result;
    for (const auto &part : model.parts) {
        result.push_back({{"part", part->id}, part.get(), nullptr});
        for (const auto &feature : part->features)
            result.push_back({{"feature", feature->id}, nullptr, feature.get()});
    }
    return result;
}

/** The text in a member that the schema has already checked. */
const std::string &text(const json::Value &value, std::string_view name) {
    return *value.member(name)->as<std::string>();
}

/** Whether an ID is the sort of thing with a number that was given out. */
bool was_given(const std::string &id, const std::string &sort, const Model &model) {
    const auto last = model.last_numbers.find(sort);
    const auto number = id.starts_with(sort + "-") ? id.substr(sort.size() + 1) : "";
    if (last == model.last_numbers.end() || number.empty() || number.size() > 10 || number.front() == '0' ||
        number.find_first_not_of("0123456789") != std::string::npos)
        return false;
    return std::stoull(number) <= last->second;
}

/** An object of the fields that are known, and those that were kept. */
json::Value with(const json::Object &unknown, json::Object known) {
    known.insert(unknown.begin(), unknown.end());
    return {std::move(known)};
}

/** The fields of an object that are not among the known ones. */
json::Object without(const json::Value &value, std::initializer_list<std::string_view> known) {
    auto result = *value.as<json::Object>();
    for (const auto &name : known)
        if (const auto found = result.find(name); found != result.end())
            result.erase(found);
    return result;
}

} // namespace

Changes compare(const Model &before, const Model &after) {
    std::map<std::string, Item, std::less<>> old;
    for (auto &item : items(before))
        old.emplace(item.entity.id, item);
    Changes result;
    for (const auto &item : items(after)) {
        const auto found = old.find(item.entity.id);
        if (found == old.end()) {
            result.added.push_back(item.entity);
            continue;
        }
        if (item.part ? item.part->name != found->second.part->name : item.feature != found->second.feature)
            result.changed.push_back(item.entity);
        old.erase(found);
    }
    for (const auto &item : items(before))
        if (old.contains(item.entity.id))
            result.removed.push_back(item.entity);
    std::map<std::string, const Parameter *, std::less<>> parameters;
    for (const auto &parameter : before.parameters)
        parameters.emplace(parameter->id, parameter.get());
    for (const auto &parameter : after.parameters) {
        const auto found = parameters.find(parameter->id);
        if (found == parameters.end())
            result.added.push_back({"parameter", parameter->id});
        else if (found->second != parameter.get())
            result.changed.push_back({"parameter", parameter->id});
        if (found != parameters.end())
            parameters.erase(found);
    }
    for (const auto &parameter : before.parameters)
        if (parameters.contains(parameter->id))
            result.removed.push_back({"parameter", parameter->id});
    if (before.units != after.units)
        result.changed.push_back({"setting", "units"});
    if (before.type != after.type || before.based_on != after.based_on)
        result.changed.push_back({"setting", "type"});
    if (before.tool_sets != after.tool_sets)
        result.changed.push_back({"setting", "toolSets"});
    return result;
}

json::Value to_json(const Model &model) {
    json::Object last_numbers;
    for (const auto &[sort, number] : model.last_numbers)
        last_numbers.emplace(sort, json::Value{static_cast<double>(number)});
    json::Array parts;
    for (const auto &part : model.parts) {
        json::Array features;
        for (const auto &feature : part->features) {
            json::Object known{{"id", {feature->id}}, {"type", {feature->type}}, {"name", {feature->name}}, {"params", {feature->params}}};
            if (!feature->formulas.empty())
                known.emplace("formulas", json::Value{feature->formulas});
            features.push_back(with(feature->unknown, std::move(known)));
        }
        parts.push_back(
            with(part->unknown, {{"id", {part->id}}, {"name", {part->name}}, {"features", {std::move(features)}}}));
    }
    json::Object known{{"lastNumbers", {std::move(last_numbers)}}, {"parts", {std::move(parts)}}};
    if (!model.parameters.empty()) {
        json::Array parameters;
        for (const auto &parameter : model.parameters) {
            json::Object fields{{"id", {parameter->id}},
                                {"name", {parameter->name}},
                                {"formula", {parameter->formula}},
                                {"kind", {std::string(params::name_of(parameter->kind))}},
                                {"typed", {std::string(parameter->typed == Units::mm ? "mm" : "in")}},
                                {"scope", {parameter->scope}}};
            if (!parameter->group.empty())
                fields.emplace("group", json::Value{parameter->group});
            parameters.push_back(with(parameter->unknown, std::move(fields)));
        }
        known.emplace("parameters", json::Value{std::move(parameters)});
    }
    return with(model.unknown, std::move(known));
}

json::Object outline_of(const Model &model) {
    json::Array tool_sets, parts;
    for (const auto &id : model.tool_sets)
        tool_sets.push_back({id});
    for (const auto &part : model.parts) {
        json::Array features;
        for (const auto &feature : part->features)
            features.push_back(
                {json::Object{{"id", {feature->id}}, {"type", {feature->type}}, {"name", {feature->name}}}});
        parts.push_back({json::Object{{"id", {part->id}}, {"name", {part->name}}, {"features", {std::move(features)}}}});
    }
    return {{"toolSets", {std::move(tool_sets)}}, {"parts", {std::move(parts)}}};
}

std::variant<Model, Refusal> from_json(const json::Value &document) {
    if (auto problem = schema::check(document, *schema::definition("document")))
        return Refusal{*problem};

    Model model;
    model.unknown = without(document, {"lastNumbers", "parts", "parameters"});
    for (const auto &[sort, number] : *document.member("lastNumbers")->as<json::Object>())
        model.last_numbers.emplace(sort, static_cast<std::uint64_t>(*number.as<double>()));
    std::set<std::string> seen;
    std::size_t place = 0;
    for (const auto &part_value : *document.member("parts")->as<json::Array>()) {
        Part part{text(part_value, "id"), text(part_value, "name"), {}, without(part_value, {"id", "name", "features"})};
        if (!was_given(part.id, "part", model) || !seen.insert(part.id).second)
            return Refusal{"`id` of a part is used twice or does not fit `lastNumbers`: " + part.id};
        for (const auto &value : *part_value.member("features")->as<json::Array>()) {
            Feature feature{text(value, "id"), text(value, "type"), text(value, "name"),
                            *value.member("params")->as<json::Object>(),
                            without(value, {"id", "type", "name", "params", "formulas"})};
            if (const auto *formulas = value.member("formulas"))
                feature.formulas = *formulas->as<json::Object>();
            const auto *rule = schema::definition("feature:" + feature.type); // none for a type from a newer HackCAD
            if (rule)
                if (auto problem = schema::check(value, *rule, "parts[" + std::to_string(place) + "]." + feature.id))
                    return Refusal{*problem};
            if ((rule && !was_given(feature.id, feature.type, model)) || !seen.insert(feature.id).second)
                return Refusal{"`id` of a feature is used twice or does not fit `lastNumbers`: " + feature.id};
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        }
        model.parts.push_back(std::make_shared<const Part>(std::move(part)));
        ++place;
    }
    if (const auto *parameters = document.member("parameters")) {
        for (const auto &value : *parameters->as<json::Array>()) {
            Parameter parameter{text(value, "id"), text(value, "name"), text(value, "formula"),
                                *params::kind_named(text(value, "kind")), text(value, "typed") == "mm" ? Units::mm : Units::inch_fractions,
                                text(value, "scope"), value.member("group") ? text(value, "group") : std::string()};
            parameter.unknown = without(value, {"id", "name", "formula", "kind", "typed", "scope", "group"});
            if (!was_given(parameter.id, "parameter", model) || !seen.insert(parameter.id).second)
                return Refusal{"`id` of a parameter is used twice or does not fit `lastNumbers`: " + parameter.id};
            if (auto problem = params::name_problem(parameter.name))
                return Refusal{"The parameter " + parameter.id + " has a name that cannot be used: " + *problem};
            if (params::named(model, parameter.name, true))
                return Refusal{"Two parameters are called " + parameter.name};
            model.parameters.push_back(std::make_shared<const Parameter>(std::move(parameter)));
        }
    }
    params::settle_all(model);
    return model;
}

Display display_of(const Model &model) { return {model.units, model.based_on == "machining"}; }

std::string write(const Model &model) { return json::write_lines(to_json(model)); }

std::variant<Model, Refusal> read(std::string_view source) {
    const auto document = json::parse(source);
    return document ? from_json(*document) : Refusal{"The text is not JSON."};
}

} // namespace core
