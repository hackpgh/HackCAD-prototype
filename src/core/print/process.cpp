#include "core/print/process.h"

#include "core/bodies.h"
#include "core/eval/model_imports.h"
#include "core/print/slot_store.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::print {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** The bodies a member can give a process: not combined into another. */
std::optional<eval::Body> own_body(const eval::Plan &plan, const std::string &id) {
    for (const auto &body : plan.bodies)
        if (body.id == id && body.merged_into.empty())
            return body;
    return std::nullopt;
}

/** The process of a body; `steps_left` ends a walk from body to body that a damaged file could make endless. */
std::string process_from(const Model &model, const eval::Plan &plan, const eval::Body &body, std::size_t steps_left);

/** A text that the first step of a body refers to; empty for none. */
std::string of_first(const eval::Body &body, const char *name) {
    if (body.steps.empty())
        return {};
    const auto found = body.steps.front().references.find(name);
    return found == body.steps.front().references.end() ? std::string() : found->second;
}

/** The process a body has when the member chose none. */
std::string own_process(const Model &model, const eval::Plan &plan, const eval::Body &body, std::size_t steps_left) {
    const auto source = of_first(body, "original");
    if (const auto *from = source.empty() || source == body.id ? nullptr : eval::body_in(plan, source); from && steps_left > 0)
        return process_from(model, plan, *from, steps_left - 1);
    if (of_first(body, "bought") == "yes")
        return "bought";
    const auto of_part = of_first(body, "process");
    return of_part.empty() ? std::string(default_process(model)) : of_part;
}

std::string process_from(const Model &model, const eval::Plan &plan, const eval::Body &body, std::size_t steps_left) {
    if (eval::model_imports::is_reference(body))
        return "ref";
    if (is_fixed(body)) // of a footprint only the cuts are made (R-LIB-004 C2)
        return "bought";
    const auto entry = entry_of(list_of(model, "bodies"), "body", json::Value{body.id});
    const auto chosen = text_in(entry, "process", "");
    return chosen.empty() ? own_process(model, plan, body, steps_left) : chosen;
}

/** Stores a process for a body, or nothing when it is the one that the body starts with. */
void store_process(Model &model, const eval::Plan &plan, const eval::Body &body, const std::string &process) {
    auto entry = entry_of(list_of(model, "bodies"), "body", json::Value{body.id});
    entry.insert_or_assign("body", json::Value{body.id});
    if (process == own_process(model, plan, body, plan.bodies.size()))
        entry.erase("process");
    else
        entry.insert_or_assign("process", json::Value{process});
    store_entry(model, "bodies", "body", std::move(entry));
}

/** The bodies of a model with every step, those after the rollback bar too. */
eval::Plan whole_plan(Model model) {
    for (auto &part : model.parts)
        if (part->marker)
            project_commands::replace(part, [](Part &all) { all.marker.reset(); });
    return eval::plan_of(model);
}

Outcome set_process(const Model &before, const json::Value &args) {
    const auto &process = *args.member("process")->as<std::string>();
    const auto plan = eval::plan_of(before);
    Applied result{before, "Process"};
    std::vector<std::string> ids;
    std::string name;
    for (const auto &item : *args.member("bodies")->as<json::Array>()) {
        const auto &id = *item.as<std::string>();
        const auto body = own_body(plan, id);
        if (!body)
            return Refusal{"There is no body " + id + "."};
        name = body_name(before, id, body->name, body->part);
        if (eval::model_imports::is_reference(*body))
            return Refusal{name + " is a reference: it is looked at, not made."};
        if (is_fixed(*body))
            return Refusal{name + " is inserted as a footprint: only its cuts are made."};
        ids.push_back(id);
    }
    for (const auto &body : plan.bodies) // in history order: a piece comes after the body it was split from
        if (std::find(ids.begin(), ids.end(), body.id) != ids.end())
            store_process(result.model, plan, body, process);
    keep_processes(before, result.model, ids);
    if (ids.size() == 1)
        result.name = name;
    return result;
}

} // namespace

std::string_view default_process(const Model &model) {
    if (model.based_on == "woodworking")
        return "cut";
    if (model.based_on == "machining")
        return "cnc";
    return "print";
}

bool is_fixed(const eval::Body &body) { return eval::model_imports::is_reference(body) || of_first(body, "as") == "footprint"; }

std::string process_of(const Model &model, const eval::Plan &plan, const eval::Body &body) {
    return process_from(model, plan, body, plan.bodies.size());
}

bool counts(std::string_view process, Output output) {
    switch (output) {
    case Output::files:
        return process != "ref" && process != "bought";
    case Output::cut_lists:
        return process == "cut";
    case Output::plates:
        return process == "print";
    case Output::parts_list:
        return process != "ref";
    case Output::checks:
        break;
    }
    return true;
}

std::vector<eval::Body> bodies_for(const Model &model, Output output) {
    std::vector<eval::Body> result;
    const auto plan = eval::plan_of(model);
    for (const auto &body : plan.bodies)
        if (body.merged_into.empty() && counts(process_of(model, plan, body), output))
            result.push_back(body);
    return result;
}

void keep_processes(const Model &before, Model &after, const std::vector<std::string> &changed) {
    const auto had = whole_plan(before), has = whole_plan(after);
    for (const auto &body : has.bodies) {
        const auto *old = eval::body_in(had, body.id);
        if (!old || is_fixed(body) || std::find(changed.begin(), changed.end(), body.id) != changed.end())
            continue;
        if (const auto process = process_of(before, had, *old); process != process_of(after, has, body))
            store_process(after, has, body, process);
    }
}

std::vector<eval::Body> printed_bodies(const Model &model) { return bodies_for(model, Output::plates); }

bool print_tab(const Model &model) { return model.based_on == "print3d" || !printed_bodies(model).empty(); }

json::Value read_print_processes(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    json::Array bodies;
    bool printed = false;
    const auto plan = eval::plan_of(*model);
    for (const auto &body : plan.bodies) {
        if (!body.merged_into.empty())
            continue;
        const auto process = process_of(*model, plan, body);
        printed = printed || process == "print";
        json::Object one{{"id", {body.id}}, {"name", {body_name(*model, body.id, body.name, body.part)}}, {"part", {body.part}}, {"process", {process}}};
        if (is_fixed(body))
            one.emplace("fixed", json::Value{true});
        bodies.push_back({std::move(one)});
    }
    return {json::Object{{"printTab", {model->based_on == "print3d" || printed}},
                         {"default", {std::string(default_process(*model))}},
                         {"bodies", {std::move(bodies)}}}};
}

std::vector<Command> process_commands() { return {{"set_process", &set_process}}; }

} // namespace core::print
