#include "core/print/process.h"

#include "core/bodies.h"
#include "core/eval/model_imports.h"
#include "core/print/slot_store.h"

#include <algorithm>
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

/** The process a body has when the member chose none: that of the library part that it is (R-LIB-014 C4), else the project's. */
std::string own_process(const Model &model, const eval::Body &body) {
    if (!body.steps.empty())
        if (const auto of_part = body.steps.front().references.find("process"); of_part != body.steps.front().references.end())
            return of_part->second;
    return std::string(default_process(model));
}

Outcome set_process(const Model &before, const json::Value &args) {
    const auto &process = *args.member("process")->as<std::string>();
    const auto plan = eval::plan_of(before);
    Applied result{before, "Process"};
    std::vector<std::string> names;
    for (const auto &item : *args.member("bodies")->as<json::Array>()) {
        const auto &id = *item.as<std::string>();
        const auto body = own_body(plan, id);
        if (!body)
            return Refusal{"There is no body " + id + "."};
        if (eval::model_imports::is_reference(*body))
            return Refusal{body_name(before, id, body->name, body->part) + " is a reference: it is looked at, not made."};
        if (process == "ref")
            return Refusal{std::string("Only a body brought in as a reference has the process ref.")};
        auto entry = entry_of(list_of(result.model, "bodies"), "body", json::Value{id});
        entry.insert_or_assign("body", json::Value{id});
        if (process == own_process(before, *body))
            entry.erase("process");
        else
            entry.insert_or_assign("process", json::Value{process});
        store_entry(result.model, "bodies", "body", std::move(entry));
        names.push_back(body_name(before, id, body->name, body->part));
    }
    if (names.size() == 1)
        result.name = names.front();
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

std::string process_of(const Model &model, const eval::Body &body) {
    if (eval::model_imports::is_reference(body))
        return "ref";
    if (eval::model_imports::is_left_out(body)) // a library part that is bought or only cuts its footprint (R-LIB-004 C2)
        return "bought";
    const auto entry = entry_of(list_of(model, "bodies"), "body", json::Value{body.id});
    return text_in(entry, "process", own_process(model, body));
}

std::vector<eval::Body> printed_bodies(const Model &model) {
    std::vector<eval::Body> result;
    for (auto &body : eval::plan_of(model).bodies)
        if (body.merged_into.empty() && process_of(model, body) == "print")
            result.push_back(std::move(body));
    return result;
}

bool print_tab(const Model &model) { return model.based_on == "print3d" || !printed_bodies(model).empty(); }

json::Value read_print_processes(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    json::Array bodies;
    bool printed = false;
    for (const auto &body : eval::plan_of(*model).bodies) {
        if (!body.merged_into.empty())
            continue;
        const auto process = process_of(*model, body);
        printed = printed || process == "print";
        bodies.push_back({json::Object{
            {"id", {body.id}}, {"name", {body_name(*model, body.id, body.name, body.part)}}, {"part", {body.part}}, {"process", {process}}}});
    }
    return {json::Object{{"printTab", {model->based_on == "print3d" || printed}},
                         {"default", {std::string(default_process(*model))}},
                         {"bodies", {std::move(bodies)}}}};
}

std::vector<Command> process_commands() { return {{"set_process", &set_process}}; }

} // namespace core::print
