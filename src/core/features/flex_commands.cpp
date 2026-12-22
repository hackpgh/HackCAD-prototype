/**
 * @file
 * The commands of snap fits, living hinges, springs and diffusers (R-FEAT-030 to R-FEAT-033).
 */
#include "core/features/flex_commands.h"

#include "core/features/command_params.h"
#include "core/features/shape_commands.h"
#include "core/model.h"
#include "core/session.h"

#include <optional>
#include <utility>
#include <string>
#include <variant>
#include <vector>

namespace core::flex_commands {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using ::features::param;
using ::features::text_of;

/** The two bodies that a feature of a type names. */
struct Pair {
    const char *type, *first, *second;
};

constexpr Pair PAIRS[] = {{"snap_fit", "hook", "catch"}, {"living_hinge", "first", "second"}, {"spring", "fixed", "moving"}};

/** Why the settings of a snap fit, hinge or spring do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &, const std::string &type, const json::Object &params) {
    for (const auto &pair : PAIRS) {
        if (type != pair.type)
            continue;
        const auto first = text_of(params, pair.first), second = text_of(params, pair.second);
        if (first.empty() || second.empty())
            return Refusal{"It takes the bodies `" + std::string(pair.first) + "` and `" + pair.second + "`."};
        if (first == second)
            return Refusal{"`" + std::string(pair.first) + "` and `" + pair.second + "` are two different bodies."};
    }
    if (type == "diffuser" && !param(params, "edge"))
        return Refusal{"A diffuser takes the `edge` of the opening it fills."};
    if (type == "spring") {
        const auto direction = text_of(params, "direction");
        if (param(params, "direction") && direction != "-x" && direction != "+x" && direction != "-y" && direction != "+y" &&
            direction != "-z" && direction != "+z")
            return Refusal{"`args.direction` is -x, +x, -y, +y, -z or +z."};
        if (const auto shown = text_of(params, "shown"); param(params, "shown") && shown != "released" && shown != "compressed")
            return Refusal{"`args.shown` is released or compressed."};
        if (!param(params, "travel"))
            return Refusal{"A spring takes the `travel` of the moving body."};
    }
    return std::nullopt;
}

Outcome add_snap_fit(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "snap_fit", "Snap fit", &refused);
}
Outcome edit_snap_fit(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "snap_fit", &refused); }
Outcome add_living_hinge(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "living_hinge", "Living hinge", &refused);
}
Outcome edit_living_hinge(const Model &before, const json::Value &args) {
    return shape_commands::edit_step(before, args, "living_hinge", &refused);
}
Outcome add_spring(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "spring", "Spring", &refused); }
Outcome edit_spring(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "spring", &refused); }
Outcome add_diffuser(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "diffuser", "Diffuser", &refused);
}
Outcome edit_diffuser(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "diffuser", &refused); }

/**
 * The sizes of the printer the steps take when they are not given (SCR-MODEL-15 E5): the nozzle, the slip fit of a snap fit's
 * clearance and the print-in-place gap of a spring's, each with whether the printer gives it.
 */
json::Value read_sizes(const Session &session, const json::Value &) {
    const auto model = session.document().snapshot();
    json::Object sizes;
    const auto *values = model->printer ? &model->printer->values : nullptr;
    for (const auto &[name, otherwise] : {std::pair{"nozzle", 0.4}, std::pair{"slip", 0.2}, std::pair{"hinge", 0.4}}) {
        double value = otherwise;
        bool given = false;
        if (values)
            if (const auto found = values->find(name); found != values->end()) {
                value = found->second;
                given = true;
            }
        sizes.emplace(name, json::Value{json::Object{{"value", {value}}, {"printer", {given}}}});
    }
    return {json::Object{{"printer", {model->printer ? model->printer->name : std::string()}}, {"sizes", {std::move(sizes)}}}};
}

} // namespace

std::vector<NamedView> views() { return {{"print_feature_sizes", &read_sizes}}; }

std::vector<Command> commands() {
    return {{"add_snap_fit", &add_snap_fit, &always_needs_bodies},         {"edit_snap_fit", &edit_snap_fit, &always_needs_bodies},
            {"add_living_hinge", &add_living_hinge, &always_needs_bodies}, {"edit_living_hinge", &edit_living_hinge, &always_needs_bodies},
            {"add_spring", &add_spring, &always_needs_bodies},             {"edit_spring", &edit_spring, &always_needs_bodies},
            {"add_diffuser", &add_diffuser, &always_needs_bodies},         {"edit_diffuser", &edit_diffuser, &always_needs_bodies}};
}

} // namespace core::flex_commands
