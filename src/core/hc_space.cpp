/**
 * @file
 * The library of a space through the C interface (R-LIB-007, R-LIB-008): read within a time limit with its requests, and changed.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/hc_support.h"
#include "core/library/publish.h"
#include "core/library/space.h"
#include "core/library/view.h"
#include "core/schema.h"

#include <chrono>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using hc_support::fail;
using hc_support::run;

namespace {

std::string text_of(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** The requests as the schema has them, and their parts added to `parts`. */
json::Array requests_of(const library::SpaceLibrary &read, library::Library &parts) {
    json::Array requests;
    for (const auto &request : read.space.requests) {
        std::string name = request.id, fault = request.fault;
        json::Array changes;
        if (fault.empty()) {
            const auto part = library::read_part(request.text, library::Origin::space);
            if (const auto *refusal = std::get_if<core::Refusal>(&part)) {
                fault = refusal->reason;
            } else {
                const auto &sent = std::get<library::Part>(part);
                name = sent.name;
                const auto *now = library::find_part(read.library, sent.id);
                changes = library::changes(now && now->origin == library::Origin::space ? now : nullptr, sent);
                if (const auto broken = library::fails_to_build(sent))
                    fault = broken->reason;
            }
        }
        if (fault.empty() || !request.text.empty())
            library::add_files(parts, {{.name = request.id + ".json", .text = request.text}}, library::Origin::space);
        requests.push_back({json::Object{{"id", {request.id}},
                                         {"name", {name}},
                                         {"owner", {request.owner}},
                                         {"sent", {request.sent}},
                                         {"state", {request.state}},
                                         {"reason", {request.reason}},
                                         {"fault", {fault}},
                                         {"changes", {std::move(changes)}}}});
    }
    return requests;
}

/** For the admin: the kept versions of each part of the space. */
json::Object earlier_of(const library::SpaceLibrary &read, const std::string &space_folder) {
    json::Object earlier;
    if (!read.space.admin || read.state != "reached")
        return earlier;
    for (const auto &part : read.library.parts) {
        if (part.origin != library::Origin::space)
            continue;
        json::Array versions;
        for (auto &version : library::earlier_versions(space_folder, part.id))
            versions.push_back(json::Value{std::move(version)});
        if (!versions.empty())
            earlier.emplace(part.id, json::Value{std::move(versions)});
    }
    return earlier;
}

hc_status refused(const std::optional<core::Refusal> &refusal) {
    return refusal ? fail(HC_BAD_COMMAND, refusal->reason.c_str()) : HC_OK;
}

/** What the last change of a library on this thread gave: `space_library_answer`. */
thread_local std::string answer;

void give(const std::string &version, const std::string &where, const std::string &file, const std::string &project = {}) {
    answer = json::write({json::Object{{"version", {version}}, {"where", {where}}, {"file", {file}}, {"project", {project}}}});
}

/** The suggestions to the member's parts as the schema has them. */
json::Array suggestions_of(const library::SpaceLibrary &read) {
    json::Array listed;
    for (const auto &one : read.space.suggestions)
        listed.push_back({json::Object{{"part", {one.part}},
                                       {"number", {one.number}},
                                       {"author", {one.author}},
                                       {"date", {one.date}},
                                       {"text", {one.text}},
                                       {"copy", {one.copy}}}});
    return listed;
}

/** Publishing, suggesting and answering a suggestion (R-LIB-009, R-LIB-010); nothing when the change is another one. */
std::optional<hc_status> change_templates(const std::string &what, const json::Value &given) {
    const auto space = text_of(given, "space"), id = text_of(given, "id"), who = text_of(given, "who");
    if (what == "publish") {
        const bool mine = text_of(given, "to") == "mine";
        const auto folder = mine ? text_of(given, "member") : space;
        if (folder.empty())
            return fail(HC_BAD_COMMAND, mine ? "Publishing to your library needs your folder." : "There is no space folder.");
        const auto done = library::publish({.folder = folder, .space = !mine, .who = who, .date = text_of(given, "date")}, text_of(given, "file"));
        if (const auto *refusal = std::get_if<core::Refusal>(&done))
            return refused(*refusal);
        give(std::get<library::Published>(done).version, std::get<library::Published>(done).where, {});
        return HC_OK;
    }
    if (what != "suggest" && what != "takeOver" && what != "closeSuggestion")
        return std::nullopt;
    if (space.empty() || id.empty())
        return fail(HC_BAD_COMMAND, "A suggestion needs the space folder and the part's ID.");
    if (what == "suggest")
        return refused(library::suggest(space, who, text_of(given, "date"), id, text_of(given, "text"), text_of(given, "copy")));
    if (what == "closeSuggestion")
        return refused(library::close_suggestion(space, who, id, text_of(given, "number"), text_of(given, "reply")));
    const auto copy = library::take_over(space, who, id, text_of(given, "number"));
    if (const auto *refusal = std::get_if<core::Refusal>(&copy))
        return refused(*refusal);
    const auto project = text_of(given, "project");
    if (!project.empty())
        if (auto refusal = library::write_project(project, std::get<std::string>(copy)))
            return refused(refusal);
    give({}, {}, std::get<std::string>(copy), project);
    return HC_OK;
}

} // namespace

hc_library *hc_read_library(const char *reading) {
    hc_library *library = nullptr;
    const auto status = run([&] {
        const auto given = json::parse(reading ? reading : "");
        if (!given)
            return fail(HC_BAD_ARGUMENT, "The reading is not JSON.");
        if (const auto problem = schema::check(*given, *schema::definition("library_reading")))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        library::Reading options{.space = text_of(*given, "space"), .member = text_of(*given, "member"), .cache = text_of(*given, "cache"),
                                 .who = text_of(*given, "who")};
        if (const auto *try_space = given->member("trySpace"))
            options.try_space = *try_space->as<bool>();
        if (const auto *patience = given->member("patienceMs"))
            options.patience = std::chrono::milliseconds(static_cast<long long>(*patience->as<double>()));
        auto read = library::load_library(options);
        library::Library requests;
        auto listed = requests_of(read, requests);
        auto earlier = earlier_of(read, options.space);
        auto text = library::to_json(read.library);
        if (auto *object = std::get_if<json::Object>(&text.content))
            object->emplace("space", json::Value{json::Object{{"state", {read.state}},
                                                              {"admin", {read.space.admin}},
                                                              {"askForApproval", {read.space.ask_for_approval}},
                                                              {"requests", {std::move(listed)}},
                                                              {"earlier", {std::move(earlier)}},
                                                              {"mayPublish", {read.state == "reached" && library::may_publish(options.space)}},
                                                              {"suggestions", {suggestions_of(read)}}}});
        library = new hc_library(std::move(read.library));
        library->requests = std::move(requests);
        library->text = json::write(text);
        return HC_OK;
    });
    if (status != HC_OK) {
        delete library;
        return nullptr;
    }
    return library;
}

hc_library *hc_request_library(const hc_library *library) {
    hc_library *requests = nullptr;
    run([&] {
        requests = new hc_library(library ? library->requests : library::Library{});
        requests->text = json::write(library::to_json(requests->library));
        return HC_OK;
    });
    return requests;
}

hc_status hc_change_space_library(const char *change) {
    if (!change)
        return fail(HC_BAD_ARGUMENT, "A change of a library needs the change.");
    return run([&] {
        const auto given = json::parse(change);
        if (!given)
            return fail(HC_BAD_COMMAND, "The change is not JSON.");
        if (const auto problem = schema::check(*given, *schema::definition("space_library_change")))
            return fail(HC_BAD_COMMAND, problem->c_str());
        const auto what = text_of(*given, "do"), space = text_of(*given, "space"), id = text_of(*given, "id");
        give({}, {}, {});
        if (const auto done = change_templates(what, *given))
            return *done;
        if (what == "save") {
            if (text_of(*given, "member").empty())
                return fail(HC_BAD_COMMAND, "Saving a part needs the member's folder.");
            return refused(library::save_part(library::Origin::user, text_of(*given, "member"), text_of(*given, "file")));
        }
        if (space.empty())
            return fail(HC_BAD_COMMAND, "There is no space folder.");
        if (what == "send") {
            const auto sent = library::send_part(space, text_of(*given, "who"), text_of(*given, "file"), text_of(*given, "date"));
            return refused(std::holds_alternative<core::Refusal>(sent) ? std::optional(std::get<core::Refusal>(sent)) : std::nullopt);
        }
        if (what == "askForApproval") {
            const auto *ask = given->member("ask");
            return refused(library::set_ask_for_approval(space, !ask || *ask->as<bool>()));
        }
        if (id.empty())
            return fail(HC_BAD_COMMAND, "The change needs the part's ID.");
        if (what == "approve")
            return refused(library::approve(space, id));
        if (what == "return")
            return refused(library::return_part(space, id, text_of(*given, "reason")));
        return refused(library::bring_back(space, id, text_of(*given, "version")));
    });
}

const char *hc_space_library_answer(void) { return answer.c_str(); }
