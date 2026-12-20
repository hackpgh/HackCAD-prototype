/**
 * @file
 * The commands of shells and drafts (R-FEAT-013 to R-FEAT-015).
 */
#include "core/features/shell_commands.h"

#include "core/features/shape_commands.h"
#include "core/kernel/shells.h"

#include <cmath>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::shell_commands {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** A setting of a feature, or null. */
const json::Value *param(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    return found == params.end() ? nullptr : &found->second;
}

/** A text setting, or empty. */
std::string text_of(const json::Object &params, const char *name) {
    const auto *value = param(params, name);
    const auto *text = value ? value->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** Why the settings of a shell do not go together (R-FEAT-013, R-FEAT-014); nothing when they do. */
std::optional<Refusal> shell_refused(const json::Object &params) {
    const auto *faces = param(params, "faces");
    if (text_of(params, "body").empty() && (!faces || !faces->as<json::Array>() || faces->as<json::Array>()->empty()))
        return Refusal{"A shell names its `body`, or the faces it leaves open."};
    if (const auto side = text_of(params, "side"); param(params, "side") && side != "inside" && side != "outside")
        return Refusal{"`args.side` is inside or outside."};
    const auto *layers_value = param(params, "layers");
    const auto *layers = layers_value ? layers_value->as<double>() : nullptr;
    if (layers_value && (!layers || (*layers != 1 && *layers != 2)))
        return Refusal{"A shell has 1 or 2 layers."};
    if (!layers || *layers != 2)
        return std::nullopt;
    if (!param(params, "gap") || !param(params, "liner"))
        return Refusal{"A shell of two layers takes a `gap` and a `liner`."};
    if (text_of(params, "side") == "outside")
        return Refusal{"A shell of two layers is made inside the body."};
    const auto *ribs_value = param(params, "ribs");
    const auto *ribs = ribs_value ? ribs_value->as<double>() : nullptr;
    if (ribs_value && (!ribs || *ribs < 0 || *ribs > kernel::MOST_RIBS || *ribs != std::floor(*ribs)))
        return Refusal{"A shell of two layers has from 0 to " + std::to_string(kernel::MOST_RIBS) + " ribs."};
    return std::nullopt;
}

/** Why the settings of a draft do not go together (R-FEAT-015); nothing when they do. */
std::optional<Refusal> draft_refused(const json::Object &params) {
    const auto *faces = param(params, "faces");
    if (!faces || !faces->as<json::Array>() || faces->as<json::Array>()->empty())
        return Refusal{"A draft takes the `faces` that lean."};
    const auto *angle_value = param(params, "angle");
    const auto *angle = angle_value ? angle_value->as<double>() : nullptr;
    if (!angle || !(*angle > 0 && *angle <= 45))
        return Refusal{"The angle of a draft is more than 0° and at most 45°."};
    const auto plane = text_of(params, "plane");
    if (!param(params, "pull") && plane != "top" && plane != "front" && plane != "right")
        return Refusal{"A draft takes a `pull` face, or a `plane`: top, front or right."};
    return std::nullopt;
}

std::optional<Refusal> refused(const Model &, const std::string &type, const json::Object &params) {
    return type == "shell" ? shell_refused(params) : draft_refused(params);
}

Outcome add_shell(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "shell", "Shell", &refused); }
Outcome edit_shell(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "shell", &refused); }
Outcome add_draft(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "draft", "Draft", &refused); }
Outcome edit_draft(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "draft", &refused); }

} // namespace

std::vector<Command> commands() {
    return {{"add_shell", &add_shell, &always_needs_bodies},
            {"edit_shell", &edit_shell, &always_needs_bodies},
            {"add_draft", &add_draft, &always_needs_bodies},
            {"edit_draft", &edit_draft, &always_needs_bodies}};
}

} // namespace core::shell_commands
