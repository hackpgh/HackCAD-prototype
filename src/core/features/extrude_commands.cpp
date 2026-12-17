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

/** The length settings of an extrude, which may be formulas: as its type states them. */
const std::vector<std::string> &lengths() { return eval::registry().at("extrude").sizes; }

/** Adds a block to a part. */
Outcome add_extrude(const Model &before, const json::Value &args) {
    std::optional<Refusal> refused;
    auto outcome = with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "extrude");
        Feature feature{"extrude-" + number, "extrude", "Extrude " + number, {}};
        result.name = feature.name;
        take_params(feature.params, args, "part");
        refused = params::take_formulas(result.model, text(args, "part"), feature, args, lengths());
        append(result, i, std::move(feature));
    });
    return refused ? Outcome{*refused} : outcome;
}

/** Changes the settings that are given. */
Outcome edit_extrude(const Model &before, const json::Value &args) {
    std::string in;
    for (const auto &part : before.parts)
        for (const auto &feature : part->features)
            if (feature->id == text(args, "feature")) {
                if (feature->type != "extrude")
                    return Refusal{"`args.feature` is not an extrude: " + feature->id};
                in = part->id;
            }
    std::optional<Refusal> refused;
    auto outcome = with_feature(before, text(args, "feature"), [&](Applied &result, auto &features, std::size_t i) {
        Feature feature = *features[i];
        take_params(feature.params, args, "feature");
        refused = params::take_formulas(result.model, in, feature, args, lengths());
        features[i] = std::make_shared<const Feature>(std::move(feature));
    });
    return refused ? Outcome{*refused} : outcome;
}

} // namespace

std::vector<Command> commands() { return {{"add_extrude", &add_extrude}, {"edit_extrude", &edit_extrude}}; }

} // namespace core::extrude_commands
