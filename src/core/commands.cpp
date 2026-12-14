#include "core/commands.h"

#include "core/schema.h"

#include <algorithm>
#include <utility>

namespace core {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** A text argument; the schema has made sure that it is there. */
const std::string &text(const json::Value &args, std::string_view name) {
    return *args.member(name)->as<std::string>();
}

/** The refusal of an ID that is not in the document. */
Refusal unknown(const std::string &field, const std::string &id) {
    return {"`args." + field + "` names no " + field + " in this document: " + id};
}

/** The place of the part or feature with an ID in a list; the length of the list when there is none. */
template <typename T> std::size_t place(const std::vector<std::shared_ptr<const T>> &list, const std::string &id) {
    const auto found = std::find_if(list.begin(), list.end(), [&](const auto &item) { return item->id == id; });
    return static_cast<std::size_t>(found - list.begin());
}

/** Changes a copy of a part or feature and puts it in the place of the original. */
template <typename T, typename Change> void replace(std::shared_ptr<const T> &original, Change change) {
    T copy = *original;
    change(copy);
    original = std::make_shared<const T>(std::move(copy));
}

/** Runs `change(model, i)` for the part that `args.part` names, `i` being its place. */
template <typename Change> Outcome with_part(const Model &before, const json::Value &args, Change change) {
    const auto &id = text(args, "part");
    const auto i = place(before.parts, id);
    if (i == before.parts.size())
        return unknown("part", id);
    Applied result{before, before.parts[i]->name};
    change(result, i);
    return result;
}

/** Runs `change(result, features, i)` for the feature that `args.feature` names, `i` being its place in its part. */
template <typename Change> Outcome with_feature(const Model &before, const json::Value &args, Change change) {
    const auto &id = text(args, "feature");
    for (std::size_t p = 0; p < before.parts.size(); ++p) {
        const auto i = place(before.parts[p]->features, id);
        if (i == before.parts[p]->features.size())
            continue;
        Applied result{before, before.parts[p]->features[i]->name};
        replace(result.model.parts[p], [&](Part &part) { change(result, part.features, i); });
        return result;
    }
    return unknown("feature", id);
}

/** Gives out the next number for a sort of ID. */
std::string next_number(Model &model, const std::string &sort) { return std::to_string(++model.last_numbers[sort]); }

/** Adds an empty part. */
Outcome create_part(const Model &before, const json::Value &args) {
    Applied result{before, text(args, "name")};
    result.model.parts.push_back(
        std::make_shared<const Part>(Part{"part-" + next_number(result.model, "part"), result.name, {}}));
    return result;
}

/** Gives a part another name. */
Outcome rename_part(const Model &before, const json::Value &args) {
    return with_part(before, args, [&](Applied &result, std::size_t i) {
        result.name = text(args, "name");
        replace(result.model.parts[i], [&](Part &part) { part.name = result.name; });
    });
}

/** Deletes a part with its features. */
Outcome delete_part(const Model &before, const json::Value &args) {
    return with_part(before, args, [](Applied &result, std::size_t i) {
        result.model.parts.erase(result.model.parts.begin() + static_cast<std::ptrdiff_t>(i));
    });
}

/** Puts every argument but the one that names a part or feature into the settings. */
void take_params(json::Object &params, const json::Value &args, std::string_view target) {
    for (const auto &[name, value] : *args.as<json::Object>())
        if (name != target)
            params[name] = value;
}

/** Adds a block to a part. */
Outcome add_extrude(const Model &before, const json::Value &args) {
    return with_part(before, args, [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "extrude");
        Feature feature{"extrude-" + number, "extrude", "Extrude " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        replace(result.model.parts[i], [&](Part &part) {
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        });
    });
}

/** Changes the settings that are given. */
Outcome edit_extrude(const Model &before, const json::Value &args) {
    for (const auto &part : before.parts)
        for (const auto &feature : part->features)
            if (feature->id == text(args, "feature") && feature->type != "extrude")
                return Refusal{"`args.feature` is not an extrude: " + feature->id};
    return with_feature(before, args, [&](Applied &, auto &features, std::size_t i) {
        replace(features[i], [&](Feature &feature) { take_params(feature.params, args, "feature"); });
    });
}

/** Gives a feature another name. */
Outcome rename_feature(const Model &before, const json::Value &args) {
    return with_feature(before, args, [&](Applied &result, auto &features, std::size_t i) {
        result.name = text(args, "name");
        replace(features[i], [&](Feature &feature) { feature.name = result.name; });
    });
}

/** Deletes one feature. */
Outcome delete_feature(const Model &before, const json::Value &args) {
    return with_feature(before, args, [](Applied &, auto &features, std::size_t i) {
        features.erase(features.begin() + static_cast<std::ptrdiff_t>(i));
    });
}

/** Shows lengths in other units. No length changes. */
Outcome set_units(const Model &before, const json::Value &args) {
    Applied result{before, "Units"};
    result.model.units = units_named(text(args, "units")).value();
    return result;
}

/** Gives the project another type or other tool sets. Parts and features stay as they are. */
Outcome set_type(const Model &before, const json::Value &args) {
    Applied result{before, "Project type"};
    auto &model = result.model;
    model.type = text(args, "type");
    model.based_on = text(args, "basedOn");
    model.tool_sets.clear();
    for (const auto &value : *args.member("toolSets")->as<json::Array>()) {
        const auto &id = *value.as<std::string>();
        if (std::find(model.tool_sets.begin(), model.tool_sets.end(), id) == model.tool_sets.end())
            model.tool_sets.push_back(id);
    }
    if (model.type == before.type && model.tool_sets != before.tool_sets)
        result.name = "Tool sets";
    return result;
}

} // namespace

const Registry &builtin_commands() {
    static const Registry commands = [] {
        Registry result;
        for (const auto &[type, apply] : {std::pair{"create_part", &create_part},
                                          {"rename_part", &rename_part},
                                          {"delete_part", &delete_part},
                                          {"add_extrude", &add_extrude},
                                          {"edit_extrude", &edit_extrude},
                                          {"rename_feature", &rename_feature},
                                          {"delete_feature", &delete_feature},
                                          {"set_type", &set_type},
                                          {"set_units", &set_units}})
            result.emplace(type, CommandType{schema::definition(std::string("command:") + type), apply});
        return result;
    }();
    return commands;
}

} // namespace core
