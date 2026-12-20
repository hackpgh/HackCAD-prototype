/**
 * @file
 * The commands of edge profiles (R-FEAT-026).
 */
#include "core/features/edge_profile_commands.h"

#include "core/features/fits.h"
#include "core/features/shape_commands.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::edge_profile_commands {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** A setting of a feature, or null. */
const json::Value *param(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    return found == params.end() ? nullptr : &found->second;
}

/** Why the settings of an edge profile do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &, const std::string &, const json::Object &params) {
    const auto *sketch = param(params, "sketch");
    if (!sketch || !sketch->as<std::string>())
        return Refusal{"An edge profile takes the `sketch` of its profile."};
    const auto *edges = param(params, "edges");
    if (!edges || !edges->as<json::Array>() || edges->as<json::Array>()->empty())
        return Refusal{"An edge profile takes the `edges` it runs round."};
    if (const auto *operation = param(params, "operation")) {
        const auto *text = operation->as<std::string>();
        if (!text || (*text != "new_body" && *text != "join" && *text != "cut"))
            return Refusal{"`args.operation` of an edge profile is new_body, join or cut."};
    }
    if (const auto *fit = param(params, "fit")) {
        const auto *text = fit->as<std::string>();
        if (!text || (*text != "none" && !features::fit_named(*text)))
            return Refusal{"`args.fit` is none, clearance, running, slip or press."};
    }
    for (const char *flag : {"upsideDown", "otherSide"})
        if (const auto *value = param(params, flag); value && !value->as<bool>())
            return Refusal{std::string("`args.") + flag + "` is true or false."};
    return std::nullopt;
}

Outcome add_edge_profile(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "edge_profile", "Edge profile", &refused);
}
Outcome edit_edge_profile(const Model &before, const json::Value &args) {
    return shape_commands::edit_step(before, args, "edge_profile", &refused);
}

} // namespace

std::vector<Command> commands() {
    return {{"add_edge_profile", &add_edge_profile, &always_needs_bodies}, {"edit_edge_profile", &edit_edge_profile, &always_needs_bodies}};
}

} // namespace core::edge_profile_commands
