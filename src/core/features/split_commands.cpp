/**
 * @file
 * The commands of splits, lips and two-part enclosures (R-FEAT-021, R-FEAT-022).
 */
#include "core/features/split_commands.h"

#include "core/features/command_params.h"
#include "core/features/shape_commands.h"
#include "core/features/shell_commands.h"
#include "core/units.h"

#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::split_commands {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using ::features::param;
using ::features::text_of;

/** The most pins, bosses or dovetails of one split. */
constexpr double MOST = 12;

/** The name of the group of a two-part enclosure (R-FEAT-022 C1). */
constexpr const char *ENCLOSURE = "Two-part enclosure";

/** Why the settings of a split do not go together (R-FEAT-021); nothing when they do. */
std::optional<Refusal> split_refused(const json::Object &params) {
    const auto plane = text_of(params, "plane");
    if (!param(params, "face") && plane != "top" && plane != "front" && plane != "right")
        return Refusal{"A split takes a `face`, or a `plane`: top, front or right."};
    for (const char *name : {"pins", "bosses", "dovetails"}) {
        const auto *value = param(params, name);
        const auto *count = value ? value->as<double>() : nullptr;
        if (value && (!count || *count < 0 || *count > MOST || *count != std::floor(*count)))
            return Refusal{"A split has from 0 to 12 pins, bosses and dovetails."};
    }
    return std::nullopt;
}

/** A setting of the printer, or what it is without one. */
double printer_value(const Model &model, const char *name, double otherwise) {
    if (!model.printer)
        return otherwise;
    const auto found = model.printer->values.find(name);
    return found == model.printer->values.end() ? otherwise : found->second;
}

/** Why the settings of a lip do not go together (R-FEAT-022); nothing when they do. */
std::optional<Refusal> lip_refused(const Model &model, const json::Object &params) {
    const bool apart = param(params, "lip") || param(params, "groove"); // R-FEAT-034: two bodies already apart
    if (apart && !param(params, "split")) {
        if (text_of(params, "lip").empty() || text_of(params, "groove").empty())
            return Refusal{"A lip between two bodies names both: `lip` and `groove`."};
        if (text_of(params, "lip") == text_of(params, "groove"))
            return Refusal{"The lip and the groove go on two different bodies."};
        if (param(params, "on"))
            return Refusal{"`args.on` belongs to a lip on a split; between two bodies `lip` names the body that carries it."};
        return std::nullopt; // the wall is measured along the seam when it is computed (C2)
    }
    if (apart)
        return Refusal{"A lip goes on a `split` or between the `lip` and `groove` bodies, not both."};
    if (text_of(params, "split").empty())
        return Refusal{"A lip names the `split` it goes on, or the `lip` and `groove` bodies."};
    if (const auto on = text_of(params, "on"); param(params, "on") && on != "back" && on != "front")
        return Refusal{"`args.on` is back or front."};
    if (!param(params, "wall"))
        return Refusal{"A lip takes the `wall` of the shell."};
    const auto *wall = param(params, "wall")->as<double>();
    const auto *given = param(params, "clearance");
    const auto *clearance = given ? given->as<double>() : nullptr;
    const double gap = clearance ? *clearance : printer_value(model, "slip", 0.2), nozzle = printer_value(model, "nozzle", 0.4);
    if (wall && (!given || clearance) && (*wall - gap) / 2 < nozzle - 1e-9) // R-FEAT-022 C5; formulas are checked when computed
        return Refusal{"The lip would be " + core::show_mm((*wall - gap) / 2) + " mm thick, thinner than the nozzle (" + core::show_mm(nozzle) +
                       " mm): the smallest wall for a lip is " + core::show_mm(2 * nozzle + gap) + " mm."};
    return std::nullopt;
}

std::optional<Refusal> refused(const Model &model, const std::string &type, const json::Object &params) {
    return type == "split" ? split_refused(params) : lip_refused(model, params);
}

Outcome add_split(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "split", "Split", &refused); }
Outcome edit_split(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "split", &refused); }
Outcome add_lip(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "lip", "Lip", &refused); }
Outcome edit_lip(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "lip", &refused); }

/** The model after one more command, or why not. */
Outcome then(const Outcome &so_far, Outcome (*apply)(const Model &, const json::Value &), json::Object args) {
    if (const auto *refusal = std::get_if<Refusal>(&so_far))
        return *refusal;
    return apply(std::get<Applied>(so_far).model, json::Value{std::move(args)});
}

/** A shell without an opening, a split at a height and a lip, as one group (R-FEAT-022 C1, C2). */
Outcome add_enclosure(const Model &before, const json::Value &args) {
    const auto &given = *args.as<json::Object>();
    const auto *wall = param(given, "wall");
    const auto *at = param(given, "at");
    if (!wall || !at || text_of(given, "body").empty())
        return Refusal{"A two-part enclosure takes the `body`, the `wall` of its shell and the height `at` which it is split."};
    const json::Value part{text_of(given, "part")}, group{std::string(ENCLOSURE)};
    const auto &body = *param(given, "body");
    Outcome outcome = Refusal{"There is no command add_shell."};
    for (const auto &command : shell_commands::commands())
        if (std::string_view(command.name) == "add_shell")
            outcome = command.apply(before, json::Value{json::Object{{"part", part}, {"body", body}, {"wall", *wall}, {"group", group}}});
    json::Object split{{"part", part},
                       {"body", body},
                       {"plane", json::Value{std::string("top")}},
                       {"offset", *at},
                       {"front", json::Value{std::string("Front shell")}},
                       {"back", json::Value{std::string("Back shell")}},
                       {"group", group}};
    if (const auto *clearance = param(given, "clearance"))
        split["clearance"] = *clearance;
    outcome = then(outcome, &add_split, std::move(split));
    if (const auto *applied = std::get_if<Applied>(&outcome)) {
        const auto number = applied->model.last_numbers.find("split");
        json::Object lip{{"part", part},
                         {"split", json::Value{"split-" + std::to_string(number == applied->model.last_numbers.end() ? 0 : number->second)}},
                         {"wall", *wall},
                         {"group", group}};
        if (const auto *clearance = param(given, "clearance"))
            lip["clearance"] = *clearance;
        if (const auto *on = param(given, "lipOn"))
            lip["on"] = *on;
        outcome = then(outcome, &add_lip, std::move(lip));
    }
    if (auto *applied = std::get_if<Applied>(&outcome))
        applied->name = ENCLOSURE;
    return outcome;
}

} // namespace

std::vector<Command> commands() {
    return {{"add_split", &add_split, &always_needs_bodies},
            {"edit_split", &edit_split, &always_needs_bodies},
            {"add_lip", &add_lip, &always_needs_bodies},
            {"edit_lip", &edit_lip, &always_needs_bodies},
            {"add_enclosure", &add_enclosure, &always_needs_bodies}};
}

} // namespace core::split_commands
