/**
 * @file
 * The command `replace_step`: a step that is opened again in its panel gets all the settings the panel shows (R-HIST-013). The
 * commands `edit_<type>` keep what they are not given, so a setting the panel leaves out, as an offset that was taken away, would
 * stay; this one takes away those the panel leaves out and then gives the others as `edit_<type>` does, with its checks. What a step
 * keeps beside its settings stays, as the outlines of a text in a font that this computer does not have (R-SKT-042 C5).
 */
#include "core/history/history.h"

#include "core/commands.h"
#include "core/project_commands.h"
#include "core/schema.h"
#include "core/sketch/args.h"

#include <cstddef>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::history {
namespace {

using sketch_args::Outcome;

/** The text of an argument; empty when it is not one. */
std::string text_in(const json::Value &args, const char *name) {
    const auto *value = args.member(name);
    const auto *text = value ? value->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** The command `edit_<type>` with the settings of `replace_step` and the step. */
json::Value edit_of(const json::Value &args) {
    json::Object edit;
    if (const auto *settings = args.member("settings"); settings && settings->as<json::Object>())
        edit = *settings->as<json::Object>();
    edit["feature"] = json::Value{text_in(args, "feature")};
    return {json::Object{{"type", {"edit_" + text_in(args, "type")}}, {"args", {std::move(edit)}}}};
}

/** The type of command that changes a step of this type; null when there is none. */
const CommandType *edit_type(const std::string &type) {
    const auto &all = builtin_commands();
    const auto found = all.find("edit_" + type);
    return found == all.end() ? nullptr : &found->second;
}

/** The settings that `edit_<type>` takes. */
const json::Object &settings_of(const CommandType &edit) {
    static const json::Object none;
    const auto *all = edit.rule->member("properties");
    all = all ? all->member("args") : nullptr;
    all = all ? all->member("properties") : nullptr;
    const auto *settings = all ? all->as<json::Object>() : nullptr;
    return settings ? *settings : none;
}

Outcome replace_step(const Model &before, const json::Value &args) {
    const auto feature = text_in(args, "feature"), type = text_in(args, "type");
    const auto *edit = type == "sketch" ? nullptr : edit_type(type);
    if (!edit)
        return Refusal{"A step of the type " + type + " cannot be given new settings."};
    const auto command = edit_of(args);
    if (auto wrong = schema::check(command, *edit->rule))
        return Refusal{*wrong};
    const auto &given = *command.member("args")->as<json::Object>();
    std::string found;
    auto cleared = project_commands::with_feature(before, feature, [&](Applied &, auto &features, std::size_t i) {
        found = features[i]->type;
        project_commands::replace(features[i], [&](Feature &step) {
            for (const auto &[name, rule] : settings_of(*edit))
                if (!given.contains(name)) {
                    step.params.erase(name);
                    step.tolerances.erase(name);
                }
            step.formulas.clear();
        });
    });
    if (auto *refused = std::get_if<Refusal>(&cleared))
        return std::move(*refused);
    if (found != type)
        return Refusal{"The step " + feature + " is not of the type " + type + "."};
    return edit->apply(std::get<Applied>(cleared).model, *command.member("args"));
}

/** Whether the settings name faces or edges: as `edit_<type>` says. */
bool replace_needs_bodies(const json::Value &args) {
    const auto *edit = edit_type(text_in(args, "type"));
    return edit && edit->needs_bodies && edit->needs_bodies(*edit_of(args).member("args"));
}

} // namespace

std::vector<Command> edit_commands() { return {{.name = "replace_step", .apply = &replace_step, .needs_bodies = &replace_needs_bodies}}; }

} // namespace core::history
