#include "core/features/extrude_commands.h"

#include "core/eval/steps.h"
#include "core/params/commands.h"
#include "core/project_commands.h"
#include "core/sketch/args.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::extrude_commands {
namespace {

using project_commands::append;
using project_commands::next_number;
using project_commands::take_params;
using project_commands::with_feature;
using project_commands::with_part;
using sketch_args::Outcome;
using sketch_args::text;

/** The length settings of a type, which may be formulas, and those of them that may be below 0: as the type states them. */
const eval::StepType &type_of(const char *type) { return eval::registry().at(type); }

/** The part that has a feature; empty when none has it. */
std::string part_of(const Model &model, const std::string &feature) {
    for (const auto &part : model.parts)
        for (const auto &one : part->features)
            if (one->id == feature)
                return part->id;
    return {};
}

/** Why the settings of an extrude do not go together; nothing when they do. */
std::optional<Refusal> refused_extrude(const Model &model, const json::Object &params) {
    const bool block = params.contains("width") || params.contains("depth"), drawn = params.contains("sketch");
    if (block == drawn)
        return Refusal{"An extrude takes either `sketch` and `regions`, or `width` and `depth`."};
    if (block && !(params.contains("width") && params.contains("depth")))
        return Refusal{"A block takes both `width` and `depth`."};
    if (drawn) {
        const auto *sketch = params.at("sketch").as<std::string>();
        bool found = false;
        for (const auto &part : model.parts)
            for (const auto &feature : part->features)
                found = found || (feature->id == *sketch && feature->type == "sketch");
        if (!found)
            return Refusal{"`args.sketch` is not a sketch: " + *sketch};
        if (!params.contains("regions"))
            return Refusal{"An extrude of a sketch takes `regions`."};
    }
    const auto direction = params.find("direction");
    if (direction != params.end() && *direction->second.as<std::string>() == "two_distances" && !params.contains("distance2"))
        return Refusal{"Two distances take `distance2`."};
    return std::nullopt;
}

/** Adds an extrude to a part: of regions of a sketch, or a block as before there were sketches. */
Outcome add_extrude(const Model &before, const json::Value &args) {
    std::optional<Refusal> refused;
    auto outcome = with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "extrude");
        Feature feature{"extrude-" + number, "extrude", "Extrude " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        const auto &type = type_of("extrude");
        refused = params::take_formulas(result.model, text(args, "part"), feature, args, type.sizes, type.either_way);
        if (!refused)
            refused = refused_extrude(result.model, feature.params);
        append(result, i, std::move(feature));
    });
    return refused ? Outcome{*refused} : outcome;
}

/** Changes the settings of a feature of a type that are given. */
Outcome edit(const Model &before, const json::Value &args, const char *type) {
    const auto in = part_of(before, text(args, "feature"));
    for (const auto &part : before.parts)
        for (const auto &feature : part->features)
            if (feature->id == text(args, "feature") && feature->type != type)
                return Refusal{"`args.feature` is not " + std::string(type == std::string("extrude") ? "an extrude" : "a push-pull") +
                               ": " + feature->id};
    std::optional<Refusal> refused;
    auto outcome = with_feature(before, text(args, "feature"), [&](Applied &result, auto &features, std::size_t i) {
        Feature feature = *features[i];
        take_params(feature.params, args, "feature");
        const auto &how = type_of(type);
        refused = params::take_formulas(result.model, in, feature, args, how.sizes, how.either_way);
        if (!refused && feature.type == "extrude")
            refused = refused_extrude(result.model, feature.params);
        features[i] = std::make_shared<const Feature>(std::move(feature));
    });
    return refused ? Outcome{*refused} : outcome;
}

Outcome edit_extrude(const Model &before, const json::Value &args) { return edit(before, args, "extrude"); }

/** Moves faces of a body (R-FEAT-003): a step at the end of the part that has the body. */
Outcome add_push_pull(const Model &before, const json::Value &args) {
    const auto *faces = args.member("faces")->as<json::Array>();
    std::string body;
    for (const auto &face : *faces) {
        const auto &of = *face.member("feature")->as<std::string>();
        if (!body.empty() && of != body)
            return Refusal{"The faces of one push-pull are on one body: " + body + " and " + of};
        body = of;
    }
    const auto part = part_of(before, body);
    if (part.empty())
        return Refusal{"There is no body " + body + "."};
    std::optional<Refusal> refused;
    auto outcome = with_part(before, part, [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "push_pull");
        Feature feature{"push_pull-" + number, "push_pull", "Push-pull " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "");
        const auto &type = type_of("push_pull");
        refused = params::take_formulas(result.model, part, feature, args, type.sizes, type.either_way);
        append(result, i, std::move(feature));
    });
    return refused ? Outcome{*refused} : outcome;
}

Outcome edit_push_pull(const Model &before, const json::Value &args) { return edit(before, args, "push_pull"); }

/** An extrude names faces when it ends at one. */
bool extrude_needs_bodies(const json::Value &args) { return args.member("toFace") != nullptr; }

/** An edit of a push-pull names faces when it gets new ones. */
bool push_pull_edit_needs_bodies(const json::Value &args) { return args.member("faces") != nullptr; }

} // namespace

std::vector<Command> commands() {
    return {{"add_extrude", &add_extrude, &extrude_needs_bodies},
            {"edit_extrude", &edit_extrude, &extrude_needs_bodies},
            {"add_push_pull", &add_push_pull, &always_needs_bodies},
            {"edit_push_pull", &edit_push_pull, &push_pull_edit_needs_bodies}};
}

} // namespace core::extrude_commands
