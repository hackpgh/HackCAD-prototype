/**
 * @file
 * The commands add_revolve, add_sweep and add_loft (R-FEAT-005, R-FEAT-006, R-FEAT-007).
 */
#include "core/features/shape_commands.h"

#include "core/eval/steps.h"
#include "core/params/commands.h"
#include "core/project_commands.h"
#include "core/sketch/args.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::shape_commands {
namespace {

using project_commands::append;
using project_commands::next_number;
using project_commands::take_params;
using project_commands::with_feature;
using project_commands::with_part;
using sketch_args::Outcome;
using sketch_args::text;

/** Whether a feature of the model is a sketch. */
bool is_sketch(const Model &model, const json::Value *id) {
    const auto *wanted = id ? id->as<std::string>() : nullptr;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (wanted && feature->id == *wanted && feature->type == "sketch")
                return true;
    return false;
}

/** A setting of the feature; null when it has none. */
const json::Value *param(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    return found == params.end() ? nullptr : &found->second;
}

/** Why the settings of a revolve, sweep or loft do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &model, const std::string &type, const json::Object &params) {
    if (type == "revolve") {
        if (!is_sketch(model, param(params, "sketch")))
            return Refusal{"`args.sketch` is not a sketch."};
        if (!param(params, "regions"))
            return Refusal{"A revolve takes `regions`."};
    }
    if (type == "sweep") {
        const bool round = params.contains("diameter"), drawn = params.contains("sketch");
        if (round == drawn)
            return Refusal{"A sweep takes either `sketch` and `regions`, or `diameter`."};
        if (drawn && (!is_sketch(model, param(params, "sketch")) || !param(params, "regions")))
            return Refusal{"A sweep of a sketch takes a sketch and `regions`."};
        const auto *path = param(params, "path");
        if (!path || !is_sketch(model, path->member("sketch")))
            return Refusal{"`args.path.sketch` is not a sketch."};
    }
    if (type == "loft") {
        const auto *profiles = param(params, "profiles");
        const auto *list = profiles ? profiles->as<json::Array>() : nullptr;
        if (!list || list->size() < 2)
            return Refusal{"A loft takes two profiles or more."};
        for (const auto &profile : *list)
            if (!is_sketch(model, profile.member("sketch")))
                return Refusal{"A profile of the loft is not in a sketch."};
    }
    return std::nullopt;
}

/** Adds a step of a type to a part. */
Outcome add(const Model &before, const json::Value &args, const std::string &type, const std::string &called) {
    std::optional<Refusal> refusal;
    auto outcome = with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, type);
        Feature feature{type + "-" + number, type, called + " " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        const auto &how = eval::registry().at(type);
        refusal = params::take_formulas(result.model, text(args, "part"), feature, args, how.sizes, how.either_way);
        if (!refusal)
            refusal = refused(result.model, type, feature.params);
        append(result, i, std::move(feature));
    });
    return refusal ? Outcome{*refusal} : outcome;
}

/** Changes the settings of a step of a type that are given. */
Outcome edit(const Model &before, const json::Value &args, const std::string &type) {
    std::string in;
    for (const auto &part : before.parts)
        for (const auto &feature : part->features)
            if (feature->id == text(args, "feature")) {
                if (feature->type != type)
                    return Refusal{"`args.feature` is not a " + type + ": " + feature->id};
                in = part->id;
            }
    std::optional<Refusal> refusal;
    auto outcome = with_feature(before, text(args, "feature"), [&](Applied &result, auto &features, std::size_t i) {
        Feature feature = *features[i];
        take_params(feature.params, args, "feature");
        if (type == "sweep" && args.member("diameter")) { // a circle instead of regions
            feature.params.erase("sketch");
            feature.params.erase("regions");
        } else if (type == "sweep" && args.member("regions")) {
            feature.params.erase("diameter");
            feature.formulas.erase("diameter");
        }
        const auto &how = eval::registry().at(type);
        refusal = params::take_formulas(result.model, in, feature, args, how.sizes, how.either_way);
        if (!refusal)
            refusal = refused(result.model, type, feature.params);
        features[i] = std::make_shared<const Feature>(std::move(feature));
    });
    return refusal ? Outcome{*refusal} : outcome;
}

Outcome add_revolve(const Model &before, const json::Value &args) { return add(before, args, "revolve", "Revolve"); }
Outcome edit_revolve(const Model &before, const json::Value &args) { return edit(before, args, "revolve"); }
Outcome add_sweep(const Model &before, const json::Value &args) { return add(before, args, "sweep", "Sweep"); }
Outcome edit_sweep(const Model &before, const json::Value &args) { return edit(before, args, "sweep"); }
Outcome add_loft(const Model &before, const json::Value &args) { return add(before, args, "loft", "Loft"); }
Outcome edit_loft(const Model &before, const json::Value &args) { return edit(before, args, "loft"); }

/** A sweep names a face when it follows one. */
bool sweep_needs_bodies(const json::Value &args) { return args.member("followFace") != nullptr; }

} // namespace

std::vector<Command> commands() {
    return {{"add_revolve", &add_revolve, nullptr},     {"edit_revolve", &edit_revolve, nullptr},
            {"add_sweep", &add_sweep, &sweep_needs_bodies}, {"edit_sweep", &edit_sweep, &sweep_needs_bodies},
            {"add_loft", &add_loft, nullptr},           {"edit_loft", &edit_loft, nullptr}};
}

} // namespace core::shape_commands
