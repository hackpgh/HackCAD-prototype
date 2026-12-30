/**
 * @file
 * The commands of patterns, mirrors, combined bodies and idler ends (R-FEAT-018 to R-FEAT-020, R-FEAT-035), on add_step() and
 * edit_step() of shape_commands. A mirror that is unlinked (`keepLinked` false, R-FEAT-019 C5) keeps the shape it has now, as
 * text in its settings `frozen` and `frozenFaces`, and of a library part what it is, in `frozenPart` (R-LIB-015 C5); linking it
 * again clears them.
 */
#include "core/features/pattern_commands.h"

#include "core/bodies.h"
#include "core/command_support.h"
#include "core/eval/model_kept_parts.h"
#include "core/eval/model_patterns.h"
#include "core/eval/plan.h"
#include "core/features/shape_commands.h"
#include "core/kernel/motion.h"
#include "core/print/process.h"
#include "core/session.h"

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::pattern_commands {
namespace {

using namespace command_support;

/** A text setting; empty when there is none. */
std::string text_in(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    const auto *value = found == params.end() ? nullptr : found->second.as<std::string>();
    return value ? *value : std::string();
}

/** Why the settings of a pattern, mirror, combine or idler end do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &model, const std::string &type, const json::Object &params) {
    if (type == "pattern") {
        const auto kind = text_in(params, "kind");
        if (kind != "linear" && kind != "circular" && kind != "path")
            return Refusal{"`args.kind` is linear, circular or path."};
        if (kind == "linear" && !params.contains("direction1"))
            return Refusal{"A linear pattern takes `direction1`."};
        if (kind == "circular" && !params.contains("axis"))
            return Refusal{"A circular pattern takes an `axis`."};
        if (kind == "path" && !params.contains("path"))
            return Refusal{"A pattern along a path takes a `path`."};
        if (text_in(params, "items") == "steps" && !params.contains("steps"))
            return Refusal{"A pattern of steps names its `steps`."};
    }
    if (type == "mirror" && text_in(params, "frozen").empty()) {
        const int planes = int(params.contains("plane")) + int(params.contains("face")) + int(params.contains("midPlane"));
        if (planes != 1)
            return Refusal{"A mirror takes one of `plane`, `face` and `midPlane`."};
    }
    if (type == "combine" && (!params.contains("body") || !params.contains("others")))
        return Refusal{"Combine takes a `body` and `others`."};
    if (type == "idler_end") {
        const auto mirror = attach::feature_of(model, text_in(params, "mirror"));
        if (!mirror || mirror->type != "mirror")
            return Refusal{"`args.mirror` is not a mirror. " + std::string(eval::model_patterns::IDLER_WHY)};
    }
    return std::nullopt;
}

Outcome add_pattern(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "pattern", "Pattern", &refused); }
Outcome edit_pattern(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "pattern", &refused); }
Outcome add_combine(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "combine", "Combine", &refused); }
Outcome edit_combine(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "combine", &refused); }
Outcome add_idler_end(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "idler_end", "Idler end", &refused);
}
Outcome edit_idler_end(const Model &before, const json::Value &args) { return shape_commands::edit_step(before, args, "idler_end", &refused); }

/** The settings with `keepLinked` turned into what the mirror keeps: its shape now when off, nothing when on (C4, C5). */
std::variant<json::Value, Refusal> with_link(const Model &before, const json::Value &args, const std::string &id) {
    const auto *link = args.member("keepLinked");
    const auto *linked = link ? link->as<bool>() : nullptr;
    if (!linked)
        return args;
    auto settings = *args.as<json::Object>();
    if (*linked) {
        settings["frozen"] = json::Value{std::string()};
        settings["frozenFaces"] = json::Value{json::Array{}};
        settings["frozenPart"] = json::Value{json::Object{}};
        return json::Value{std::move(settings)};
    }
    const auto feature = attach::feature_of(before, id);
    if (feature && !text_in(feature->params, "frozen").empty())
        return args; // already its own body
    if (feature && text_in(feature->params, "items") == "steps")
        return Refusal{"Only a mirror of a whole body can be unlinked."};
    // As the mirror left it: the steps after it on its body stay, and are computed on what is kept.
    auto own = eval::plan_of(before, id);
    for (auto &body : own.bodies)
        if (body.id == id && !body.steps.empty())
            body.steps.erase(body.steps.begin() + 1, body.steps.end());
    const auto made = core::solid(own, id);
    if (!made || !*made)
        return Refusal{"The mirror has no shape to keep: " + (made ? made->failure().reason : std::string("it is not built."))};
    const auto kept = keep_shape(***made);
    if (const auto *refusal = std::get_if<Refusal>(&kept))
        return *refusal;
    settings["frozen"] = json::Value{std::get<KeptShape>(kept).text};
    settings["frozenFaces"] = json::Value{std::get<KeptShape>(kept).faces};
    const auto plan = print::whole_plan(before); // a footprint may come after the mirror, and after the rollback bar
    if (const auto *body = eval::body_in(plan, id))
        settings["frozenPart"] = eval::model_kept_parts::kept(plan, *body, ***made);
    return json::Value{std::move(settings)};
}

Outcome add_mirror(const Model &before, const json::Value &args) { return shape_commands::add_step(before, args, "mirror", "Mirror", &refused); }

Outcome edit_mirror(const Model &before, const json::Value &args) {
    const auto changed = with_link(before, args, text(args, "feature"));
    if (const auto *refusal = std::get_if<Refusal>(&changed))
        return *refusal;
    auto outcome = shape_commands::edit_step(before, std::get<json::Value>(changed), "mirror", &refused);
    if (auto *applied = std::get_if<Applied>(&outcome))
        print::keep_processes(before, applied->model); // that of the original, when the copy had it
    return outcome;
}

/**
 * Whether the body of a mirror can be made an idler end (R-FEAT-020 C4): `{"enabled": true}`, or false with why, in words for
 * people. `args.mirror` names the mirror.
 */
json::Value read_idler_offer(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto id = text(args, "mirror");
    const auto refuse = [](const std::string &why) { return json::Value{json::Object{{"enabled", {false}}, {"why", {why}}}}; };
    const auto feature = attach::feature_of(*model, id);
    if (!feature || feature->type != "mirror" || text_in(feature->params, "items") == "steps")
        return refuse(std::string(eval::model_patterns::IDLER_WHY));
    const auto shape = core::shape(*model, id);
    if (!shape || !*shape)
        return refuse(std::string(eval::model_patterns::IDLER_WHY));
    const auto has = eval::model_patterns::motor_footprint(**shape);
    if (!has || !*has)
        return refuse(std::string(eval::model_patterns::IDLER_WHY));
    return {json::Object{{"enabled", {true}}}};
}

} // namespace

std::variant<KeptShape, Refusal> keep_shape(const eval::Solid &solid, const ShapeReader &read_back) {
    const auto text = kernel::shape_text(solid.shape);
    if (!text)
        return Refusal{"The mirror's shape cannot be kept: " + text.failure().reason};
    if (const auto back = read_back(*text); !back) // or the copy would be lost with its link
        return Refusal{"The mirror's shape cannot be kept: " + back.failure().reason};
    json::Array faces;
    for (const auto &names : solid.faces) {
        json::Array one;
        for (const auto &name : names)
            one.push_back(json::Value{name});
        faces.push_back(json::Value{std::move(one)});
    }
    return KeptShape{*text, std::move(faces)};
}

std::vector<Command> commands() {
    return {{"add_pattern", &add_pattern, nullptr},       {"edit_pattern", &edit_pattern, nullptr},
            {"add_mirror", &add_mirror, &always_needs_bodies}, {"edit_mirror", &edit_mirror, &always_needs_bodies},
            {"add_combine", &add_combine, nullptr},       {"edit_combine", &edit_combine, nullptr},
            {"add_idler_end", &add_idler_end, nullptr},   {"edit_idler_end", &edit_idler_end, nullptr}};
}

std::vector<NamedView> views() { return {{"idler_offer", &read_idler_offer, true}}; }

} // namespace core::pattern_commands
