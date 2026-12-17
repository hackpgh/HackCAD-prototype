#include "core/project_commands.h"

#include "core/params/commands.h"
#include "core/sketch/args.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::project_commands {
namespace {

using sketch_args::Outcome;
using sketch_args::text;

/** Adds an empty part. */
Outcome create_part(const Model &before, const json::Value &args) {
    Applied result{before, text(args, "name")};
    result.model.parts.push_back(
        std::make_shared<const Part>(Part{"part-" + next_number(result.model, "part"), result.name, {}}));
    return result;
}

/** Gives a part another name. */
Outcome rename_part(const Model &before, const json::Value &args) {
    std::optional<Refusal> refused;
    auto outcome = with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        result.name = text(args, "name");
        replace(result.model.parts[i], [&](Part &part) { part.name = result.name; });
        refused = params::rename_part(before, result.model, text(args, "part"));
    });
    return refused ? Outcome{*refused} : outcome;
}

/** Deletes a part with its features and its parameters. */
Outcome delete_part(const Model &before, const json::Value &args) {
    std::optional<Refusal> refused;
    auto outcome = with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        result.model.parts.erase(result.model.parts.begin() + static_cast<std::ptrdiff_t>(i));
        refused = params::delete_part(before, result.model, text(args, "part"));
    });
    return refused ? Outcome{*refused} : outcome;
}

/** Gives a feature another name. */
Outcome rename_feature(const Model &before, const json::Value &args) {
    return with_feature(before, text(args, "feature"), [&](Applied &result, auto &features, std::size_t i) {
        result.name = text(args, "name");
        replace(features[i], [&](Feature &feature) { feature.name = result.name; });
    });
}

/** Deletes one feature. */
Outcome delete_feature(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    for (std::size_t p = 0; p < before.parts.size(); ++p) {
        const auto i = place(before.parts[p]->features, id);
        if (i == before.parts[p]->features.size())
            continue;
        Applied result{before, before.parts[p]->features[i]->name};
        replace(result.model.parts[p], [&](Part &part) {
            part.features.erase(part.features.begin() + static_cast<std::ptrdiff_t>(i));
            if (part.marker && i < *part.marker)
                --*part.marker; // the bar stays after the same step (R-HIST-008 C3)
            if (part.marker && *part.marker >= part.features.size())
                part.marker.reset();
        });
        return result;
    }
    return unknown("feature", id);
}

/** Adds a datum plane to a part. */
Outcome add_plane(const Model &before, const json::Value &args) {
    return with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "plane");
        Feature feature{"plane-" + number, "plane", "Plane " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        append(result, i, std::move(feature));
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

std::vector<Command> commands() {
    return {{"create_part", &create_part},       {"rename_part", &rename_part}, {"delete_part", &delete_part},
            {"add_plane", &add_plane},           {"rename_feature", &rename_feature},
            {"delete_feature", &delete_feature}, {"set_type", &set_type},       {"set_units", &set_units}};
}

Refusal unknown(const std::string &field, const std::string &id) {
    return {"`args." + field + "` names no " + field + " in this document: " + id};
}

std::string next_number(Model &model, const std::string &sort) { return std::to_string(++model.last_numbers[sort]); }

void take_params(json::Object &params, const json::Value &args, std::string_view target) {
    for (const auto &[name, value] : *args.as<json::Object>())
        if (name != target)
            params[name] = value;
}

} // namespace core::project_commands
