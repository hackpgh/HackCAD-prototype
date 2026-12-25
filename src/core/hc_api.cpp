/**
 * @file
 * The C interface, passed on to the core's C++ code.
 */
#include "hackcad/hc_api.h"

#include "core/attach/repair.h"
#include "core/bodies.h"
#include "core/commands.h"
#include "core/context.h"
#include "core/hc_support.h"
#include "core/messages.h"
#include "core/eval/cache.h"
#include "core/eval/key.h"
#include "core/eval/views.h"
#include "core/queries.h"
#include "core/schema.h"
#include "core/starters.h"
#include "core/title.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

thread_local std::string last_error;
thread_local std::string newer_version; ///< For hc_newer_app_version().

using hc_support::fail;
using hc_support::no_document;
using hc_support::OwnedMesh;
using hc_support::run;

/** Has the model of the document rebuilt, when a shape may be different now. Returns at once. */
void rebuild(hc_context &context) {
    context.rebuild_waits = false;
    const auto &document = context.session->document();
    context.worker.request(eval::plan_of(*document.snapshot()), document.revision());
}

/** Puts another project in the place of the one that is open. */
void replace(hc_context &context, std::unique_ptr<core::Session> session) {
    context.session = std::move(session);
    context.worker.clear();
    context.rebuild_events.clear();
    context.previewer.cancel();
    context.ghost.reset();
    context.rebuild_waits = false;
    if (context.session)
        rebuild(context);
}

/** Takes over what the worker has for this thread. */
void take(hc_context &context) {
    for (const auto &event : context.worker.take())
        context.rebuild_events.push_back(eval::to_json(event));
}

/**
 * How long a command that needs the bodies of the model as it is now may wait for them. A rebuild is mostly over
 * before anyone can ask, and a script need not care then.
 */
constexpr std::chrono::milliseconds PATIENCE{100};

/** Whether a text in these arguments names a body whose faces and edges have changed under the caller: their numbers mean others now. */
bool names_replaced(const eval::Worker &worker, const json::Value &args) {
    if (const auto *text = args.as<std::string>())
        return worker.replaced(*text);
    if (const auto *list = args.as<json::Array>())
        return std::ranges::any_of(*list, [&](const auto &one) { return names_replaced(worker, one); });
    if (const auto *object = args.as<json::Object>())
        return std::ranges::any_of(*object, [&](const auto &one) { return names_replaced(worker, one.second); });
    return false;
}

/** Whether a command, by its type and arguments, reads faces or edges of bodies, as its module says (core/modules.h). */
bool needs_bodies(const std::string &type, const json::Value &args) {
    const auto found = core::builtin_commands().find(type);
    return found != core::builtin_commands().end() && found->second.needs_bodies && found->second.needs_bodies(args);
}

constexpr const char *BUSY = "The model is still being rebuilt. Try again when that is done.";

/** Undo or redo. */
hc_status step(hc_context *context, uint64_t *revision, bool (core::Session::*function)(), const char *nothing) {
    if (!context)
        return fail(HC_BAD_ARGUMENT, "Undo and redo need a context.");
    if (!context->session)
        return no_document();
    return run([&] {
        if (!(*context->session.*function)())
            return fail(HC_NOTHING_TO_DO, nothing);
        rebuild(*context);
        if (revision)
            *revision = context->session->document().revision();
        return HC_OK;
    });
}

/** The profiles a shell passed, or the built-in ones. */
const core::Profiles &types_in(const hc_profiles *profiles) {
    return profiles ? profiles->profiles : core::builtin_profiles();
}

/** Opens a file. */
hc_status open_project(hc_context *context, const char *path, bool even_if_newer) {
    if (!context || !path)
        return fail(HC_BAD_ARGUMENT, "Opening needs a context and a path.");
    return run([&] {
        core::Opening how;
        how.even_if_newer = even_if_newer;
        auto opened = core::Session::open(path, how, context->recovery);
        if (const auto *refusal = std::get_if<core::Refusal>(&opened))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        if (auto *newer = std::get_if<core::NewerFile>(&opened)) {
            newer_version = std::move(newer->app_version);
            return fail(HC_NEWER_FILE, newer->reason.c_str());
        }
        replace(*context, std::get<std::unique_ptr<core::Session>>(std::move(opened)));
        return HC_OK;
    });
}

/** The answer to measuring what is not there, or cannot be measured. */
hc_status fail_measuring(const kernel::Failure &problem) {
    return fail(problem.error == kernel::Error::bad_input ? HC_NOT_FOUND : HC_NO_SHAPE, problem.reason.c_str());
}

/** Runs a function with a body as the last rebuild that was taken over left it: what is on the screen. */
template <typename Function> hc_status with_body(hc_context *context, const char *body, Function function) {
    if (!context || !body)
        return fail(HC_BAD_ARGUMENT, "This needs a context and a body.");
    if (!context->session)
        return no_document();
    return run([&] {
        const auto shown = context->worker.shown(); // stays, whatever the function does
        const auto *found = shown->body(body);
        if (found && found->solid)
            return function(*found);
        if (found)
            for (const auto &step : found->steps)
                if (step.failure)
                    return fail(HC_NO_SHAPE, step.failure->reason.c_str());
        if (found || !eval::plan_of(*context->session->document().snapshot(), body).bodies.empty())
            return fail(HC_NO_SHAPE, (std::string("The body `") + body + "` is not built yet.").c_str());
        return fail(HC_NOT_FOUND, (std::string("There is no body `") + body + "`.").c_str());
    });
}

} // namespace

hc_status hc_support::fail(hc_status status, const char *reason) noexcept {
    try {
        last_error = reason;
    } catch (...) {
        last_error.clear();
    }
    return status;
}

const char *hc_app_name(void) {
    static const std::string name = core::title();
    return name.c_str();
}

const char *hc_messages(void) {
    static const std::string text = messages::register_text();
    return text.c_str();
}

const char *hc_last_error(void) { return last_error.c_str(); }

int hc_schema_version(void) { return schema::version(); }

hc_context *hc_create(void) {
    hc_context *context = nullptr;
    run([&] {
        context = new hc_context;
        return HC_OK;
    });
    return context;
}

void hc_destroy(hc_context *context) { delete context; }

hc_status hc_new(hc_context *context) {
    if (!context)
        return fail(HC_BAD_ARGUMENT, "hc_new needs a context.");
    return run([&] {
        replace(*context, std::make_unique<core::Session>(core::Project(), "", context->recovery));
        return HC_OK;
    });
}

hc_profiles *hc_load_profiles(const char *space_folder) {
    hc_profiles *profiles = nullptr;
    run([&] {
        auto loaded = core::load_profiles(space_folder ? space_folder : "");
        auto text = json::write(core::to_json(loaded));
        profiles = new hc_profiles{std::move(loaded), std::move(text)};
        return HC_OK;
    });
    return profiles;
}

const char *hc_profiles_text(const hc_profiles *profiles) { return profiles ? profiles->text.c_str() : ""; }

void hc_free_profiles(hc_profiles *profiles) { delete profiles; }

hc_status hc_new_of_type(hc_context *context, const hc_profiles *profiles, const char *type, const char *units) {
    const hc_start start{type, units, nullptr, nullptr, 0};
    return hc_new_project(context, profiles, &start);
}

hc_status hc_new_project(hc_context *context, const hc_profiles *profiles, const hc_start *start) {
    return hc_new_from_starter(context, profiles, start, nullptr);
}

hc_status hc_new_from_starter(hc_context *context, const hc_profiles *profiles, const hc_start *start, const char *starter) {
    if (!context || !start || !start->type || (start->tool_set_count && !start->tool_sets))
        return fail(HC_BAD_ARGUMENT, "A new project needs a context and the ID of a type.");
    const auto *made_of = starter ? core::find_starter(starter) : nullptr;
    if (starter && !made_of)
        return fail(HC_NOT_FOUND, (std::string("There is no template `") + starter + "`.").c_str());
    return run([&] {
        const auto &all = types_in(profiles);
        const auto *found = core::find_type(all, start->type);
        if (!found)
            return fail(HC_NOT_FOUND, (std::string("There is no project type `") + start->type + "`.").c_str());
        core::Project project;
        project.model = core::new_model(*found);
        project.name = start->name ? start->name : "";
        if (start->units) {
            const auto chosen = core::units_named(start->units);
            if (!chosen)
                return fail(HC_BAD_ARGUMENT, (std::string("There are no units `") + start->units + "`.").c_str());
            project.model.units = *chosen;
        }
        const auto can_add = core::addable(all, *found);
        auto &added = project.model.tool_sets;
        for (std::size_t i = 0; i < start->tool_set_count; ++i) {
            const std::string id = start->tool_sets[i] ? start->tool_sets[i] : "";
            if (std::find(can_add.begin(), can_add.end(), id) == can_add.end())
                return fail(HC_NOT_FOUND, ("There is no tool set `" + id + "` to add to this type.").c_str());
            if (std::find(added.begin(), added.end(), id) == added.end())
                added.push_back(id);
        }
        if (made_of) {
            auto built = core::build_starter(*made_of, std::move(project.model));
            if (const auto *refusal = std::get_if<core::Refusal>(&built))
                return fail(HC_BAD_FILE, refusal->reason.c_str());
            project.model = std::get<core::Model>(std::move(built));
        }
        replace(*context, std::make_unique<core::Session>(std::move(project), "", context->recovery));
        return HC_OK;
    });
}

hc_status hc_new_from_sample(hc_context *context, const char *path, const char *name) {
    if (!context || !path)
        return fail(HC_BAD_ARGUMENT, "Starting from a sample needs a context and its file.");
    return run([&] {
        auto opened = core::open(path);
        if (const auto *refusal = std::get_if<core::Refusal>(&opened))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        if (const auto *newer = std::get_if<core::NewerFile>(&opened))
            return fail(HC_NEWER_FILE, newer->reason.c_str());
        auto project = std::get<core::Project>(std::move(opened));
        project.extras = nullptr; // a new project: nothing of the sample's file is kept but its model
        project.name = name ? name : "";
        replace(*context, std::make_unique<core::Session>(std::move(project), "", context->recovery));
        return HC_OK;
    });
}

hc_status hc_get_outline(hc_context *context, const char **outline) {
    if (outline)
        *outline = nullptr;
    if (!context || !outline)
        return fail(HC_BAD_ARGUMENT, "hc_get_outline needs a context and a place for the answer.");
    if (!context->session)
        return no_document();
    return run([&] {
        context->outline = json::write(core::outline_view(*context->session));
        *outline = context->outline.c_str();
        return HC_OK;
    });
}

hc_status hc_get_project(hc_context *context, const hc_profiles *profiles, hc_project *project) {
    if (project)
        *project = {};
    if (!context || !project)
        return fail(HC_BAD_ARGUMENT, "hc_get_project needs a context and a place for the answer.");
    if (!context->session)
        return no_document();
    return run([&] {
        const auto &facts = context->project =
            core::facts_of(*context->session->document().snapshot(), types_in(profiles));
        *project = {facts.type.c_str(), facts.used_type.c_str(), facts.units.c_str(), facts.precision.c_str()};
        return HC_OK;
    });
}

hc_status hc_query(hc_context *context, const char *view, const char *arguments, const char **result) {
    if (result)
        *result = nullptr;
    if (!context || !view || !arguments || !result)
        return fail(HC_BAD_ARGUMENT, "hc_query needs a context, a view, its arguments and a place for the answer.");
    if (!context->session)
        return no_document();
    return run([&] {
        if (std::string_view(view) == "rebuild") { // the only one that is not about the document
            const auto args = json::parse(arguments);
            if (!args || schema::check(*args, *schema::definition("query:rebuild"), "args"))
                return fail(HC_BAD_ARGUMENT, "The arguments of the view `rebuild` are `{}`.");
            context->view = json::write(eval::read_rebuild(context->worker, core::attach::sketches_to_check(*context->session->document().snapshot())));
            *result = context->view.c_str();
            return HC_OK;
        }
        const auto found = core::views().find(view);
        if (found == core::views().end())
            return fail(HC_NOT_FOUND, (std::string("There is no view `") + view + "`.").c_str());
        const auto args = json::parse(arguments);
        if (!args)
            return fail(HC_BAD_ARGUMENT, "The arguments are not JSON.");
        if (const auto problem = schema::check(*args, *found->second.arguments, "args"))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        if (found->second.needs_bodies &&
            (context->worker.busy() || context->rebuild_waits || names_replaced(context->worker, *args))) // no waiting: asked while a pointer moves
            return fail(HC_BUSY, BUSY);
        context->view = json::write(found->second.read(*context->session, *args));
        *result = context->view.c_str();
        return HC_OK;
    });
}

/** A view to read beside the window: the model it reads, never changed, and what it gave. */
struct hc_apart {
    std::shared_ptr<const core::Model> model;
    json::Value args;
    core::ReadApart read;
    std::string result;
};

hc_status hc_query_apart(hc_context *context, const char *view, const char *arguments, hc_apart **apart) {
    if (apart)
        *apart = nullptr;
    if (!context || !view || !arguments || !apart)
        return fail(HC_BAD_ARGUMENT, "hc_query_apart needs a context, a view, its arguments and a place for the answer.");
    if (!context->session)
        return no_document();
    return run([&] {
        const auto found = core::apart_views().find(view);
        if (found == core::apart_views().end())
            return fail(HC_NOT_FOUND, (std::string("The view `") + view + "` cannot be read apart.").c_str());
        auto args = json::parse(arguments);
        if (!args)
            return fail(HC_BAD_ARGUMENT, "The arguments are not JSON.");
        if (const auto problem = schema::check(*args, *core::views().at(found->first).arguments, "args"))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        *apart = new hc_apart{context->session->document().snapshot(), std::move(*args), found->second, {}};
        return HC_OK;
    });
}

hc_status hc_read_apart(hc_apart *apart, hc_stop stop, void *user, const char **result) {
    if (result)
        *result = nullptr;
    if (!apart || !result)
        return fail(HC_BAD_ARGUMENT, "hc_read_apart needs what hc_query_apart() took and a place for the answer.");
    return run([&] {
        const auto stopped = [stop, user] { return stop && stop(user) != 0; };
        auto read = apart->read(*apart->model, apart->args, stop ? std::function<bool()>(stopped) : std::function<bool()>());
        if (stopped())
            return fail(HC_STOPPED, "The view was not wanted any more.");
        apart->result = json::write(read);
        *result = apart->result.c_str();
        return HC_OK;
    });
}

void hc_free_apart(hc_apart *apart) { delete apart; }

hc_status hc_show_length(hc_context *context, double length, hc_length *shown) {
    if (shown)
        *shown = {};
    if (!context || !shown || !std::isfinite(length))
        return fail(HC_BAD_ARGUMENT, "hc_show_length needs a context, a finite length and a place for the texts.");
    if (!context->session)
        return no_document();
    return run([&] {
        const auto display = core::display_of(*context->session->document().snapshot());
        auto result = core::show_length(length, display);
        context->length = std::move(result.text);
        context->other_length = core::show_in_other_units(length, display);
        *shown = {context->length.c_str(), context->other_length.c_str(), result.rounded};
        return HC_OK;
    });
}

hc_status hc_read_length(hc_context *context, const char *text, double *length) {
    if (!context || !text || !length)
        return fail(HC_BAD_ARGUMENT, "hc_read_length needs a context, a text and a place for the length.");
    if (!context->session)
        return no_document();
    return run([&] {
        const auto result = core::read_length(text, context->session->document().snapshot()->units);
        if (const auto *problem = std::get_if<core::NotALength>(&result))
            return fail(problem->expression ? HC_FORMULA : HC_BAD_LENGTH, problem->reason.c_str());
        *length = std::get<double>(result);
        return HC_OK;
    });
}

hc_status hc_open(hc_context *context, const char *path) { return open_project(context, path, false); }

hc_status hc_open_newer(hc_context *context, const char *path) { return open_project(context, path, true); }

const char *hc_newer_app_version(void) { return newer_version.c_str(); }

hc_status hc_save(hc_context *context, const char *path) {
    if (!context || !path)
        return fail(HC_BAD_ARGUMENT, "hc_save needs a context and a path.");
    if (!context->session)
        return no_document();
    return run([&] {
        const auto refusal = context->session->save(path);
        return refusal ? fail(HC_BAD_FILE, refusal->reason.c_str()) : HC_OK;
    });
}

hc_status hc_close(hc_context *context) {
    if (!context)
        return fail(HC_BAD_ARGUMENT, "hc_close needs a context.");
    if (!context->session)
        return no_document();
    return run([&] {
        replace(*context, nullptr);
        return HC_OK;
    });
}

namespace {

/** Runs a command, and has the model rebuilt now or, `later`, when somebody asks for it. */
hc_status execute(hc_context *context, const char *command, uint64_t *revision, bool later) {
    if (!context || !command)
        return fail(HC_BAD_ARGUMENT, "Running a command needs a context and a command.");
    if (!context->session)
        return no_document();
    return run([&] {
        if (context->worker.has_news() || context->rebuild_waits) // only then is it worth reading the command twice
            if (const auto read = json::parse(command))
                if (const auto *type = read->member("type"), *args = read->member("args");
                    type && args && type->as<std::string>() && needs_bodies(*type->as<std::string>(), *args)) {
                    if (context->rebuild_waits) // it names faces or edges of the model as it is now
                        rebuild(*context);
                    if (!context->worker.wait(PATIENCE) || names_replaced(context->worker, *args))
                        return fail(HC_BUSY, BUSY);
                }
        const auto result = context->session->execute(command);
        if (const auto *refusal = std::get_if<core::Refusal>(&result))
            return fail(HC_BAD_COMMAND, refusal->reason.c_str());
        if (later)
            context->rebuild_waits = true;
        else
            rebuild(*context);
        if (revision)
            *revision = std::get<std::uint64_t>(result);
        return HC_OK;
    });
}

} // namespace

hc_status hc_execute(hc_context *context, const char *command, uint64_t *revision) { return execute(context, command, revision, false); }

hc_status hc_execute_later(hc_context *context, const char *command, uint64_t *revision) { return execute(context, command, revision, true); }

hc_status hc_request_rebuild(hc_context *context) {
    if (!context)
        return fail(HC_BAD_ARGUMENT, "hc_request_rebuild needs a context.");
    if (!context->session)
        return no_document();
    return run([&] {
        if (context->rebuild_waits)
            rebuild(*context);
        return HC_OK;
    });
}

hc_status hc_undo(hc_context *context, uint64_t *revision) {
    return step(context, revision, &core::Session::undo, "There is nothing to undo.");
}

hc_status hc_redo(hc_context *context, uint64_t *revision) {
    return step(context, revision, &core::Session::redo, "There is nothing to redo.");
}

hc_status hc_poll_events(hc_context *context, const char **events) {
    if (events)
        *events = nullptr;
    if (!context || !events)
        return fail(HC_BAD_ARGUMENT, "hc_poll_events needs a context and a place for the events.");
    if (!context->session)
        return no_document();
    return run([&] {
        take(*context);
        auto all = context->session->document().events();
        all.insert(all.end(), context->rebuild_events.begin(), context->rebuild_events.end());
        hc_support::preview_events(*context, all);
        context->events = json::write({std::move(all)});
        context->session->clear_events();
        context->rebuild_events.clear();
        *events = context->events.c_str();
        return HC_OK;
    });
}

hc_status hc_wait_rebuild(hc_context *context, int milliseconds) {
    if (!context || milliseconds < 0)
        return fail(HC_BAD_ARGUMENT, "hc_wait_rebuild needs a context and a time.");
    if (!context->session)
        return no_document();
    return run([&] {
        if (context->rebuild_waits)
            rebuild(*context);
        if (!context->worker.wait(std::chrono::milliseconds(milliseconds)))
            return fail(HC_BUSY, BUSY);
        take(*context);
        return HC_OK;
    });
}

hc_status hc_on_rebuild(hc_context *context, hc_wake wake, void *user) {
    if (!context)
        return fail(HC_BAD_ARGUMENT, "hc_on_rebuild needs a context.");
    return run([&] {
        context->worker.set_listener(wake ? std::function<void()>([wake, user] { wake(user); }) : nullptr);
        context->previewer.set_listener(wake ? std::function<void()>([wake, user] { wake(user); }) : nullptr);
        return HC_OK;
    });
}

hc_status hc_use_recovery(hc_context *context, const char *folder, hc_clock clock, void *user) {
    if (!context || !folder)
        return fail(HC_BAD_ARGUMENT, "hc_use_recovery needs a context and a folder.");
    return run([&] {
        core::Recovery recovery;
        recovery.folder = folder;
        if (clock)
            recovery.clock = [clock, user] { return clock(user); };
        if (context->session && !context->session->use(recovery))
            return fail(HC_BAD_ARGUMENT, "hc_use_recovery has to be called before the first change.");
        context->recovery = std::move(recovery);
        return HC_OK;
    });
}

hc_status hc_tick(hc_context *context) {
    if (!context)
        return fail(HC_BAD_ARGUMENT, "hc_tick needs a context.");
    return run([&] {
        if (context->session)
            context->session->tick();
        return HC_OK;
    });
}

hc_status hc_get_save_state(hc_context *context, hc_save_state *state) {
    if (state)
        *state = {};
    if (!context || !state)
        return fail(HC_BAD_ARGUMENT, "hc_get_save_state needs a context and a place for the state.");
    if (!context->session)
        return no_document();
    return run([&] {
        context->state = context->session->state();
        context->path = context->session->path();
        state->unsaved = context->state.unsaved;
        state->copy_time = context->state.copied.value_or(0);
        state->problem = context->state.problem.empty() ? nullptr : context->state.problem.c_str();
        state->path = context->path.empty() ? nullptr : context->path.c_str();
        return HC_OK;
    });
}

hc_status hc_list_recoverable(hc_context *context, const char **projects) {
    if (projects)
        *projects = nullptr;
    if (!context || !projects)
        return fail(HC_BAD_ARGUMENT, "hc_list_recoverable needs a context and a place for the projects.");
    return run([&] {
        json::Array list;
        if (!context->recovery.folder.empty())
            for (const auto &found : core::find_recoverable(context->recovery.folder))
                list.push_back({json::Object{{"id", {found.id}},
                                             {"name", {found.name}},
                                             {"path", {found.path}},
                                             {"changes", {static_cast<double>(found.changes)}},
                                             {"lastChange", {static_cast<double>(found.last_change)}}}});
        context->recoverable = json::write({std::move(list)});
        *projects = context->recoverable.c_str();
        return HC_OK;
    });
}

hc_status hc_restore(hc_context *context, const char *id, hc_restored *result) {
    if (result)
        *result = {};
    if (!context || !id)
        return fail(HC_BAD_ARGUMENT, "hc_restore needs a context and the ID of a project.");
    return run([&] {
        auto restored = core::Session::restore(id, context->recovery);
        if (const auto *refusal = std::get_if<core::Refusal>(&restored))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        auto &project = std::get<core::Session::Restored>(restored);
        if (result)
            *result = {project.left_out, project.last_change};
        replace(*context, std::move(project.session));
        return HC_OK;
    });
}

hc_status hc_discard_recovery(hc_context *context, const char *id) {
    if (!context || !id)
        return fail(HC_BAD_ARGUMENT, "hc_discard_recovery needs a context and the ID of a project.");
    return run([&] {
        const auto keeper = core::Keeper::adopt(context->recovery, id);
        if (!keeper)
            return fail(HC_NOT_FOUND, "The recovery data is gone, or the project is open in another HackCAD.");
        keeper->clear();
        return HC_OK;
    });
}

hc_status hc_fetch_mesh(hc_context *context, const char *body, double chord, double angle, const hc_mesh **mesh) {
    if (mesh)
        *mesh = nullptr;
    if (!mesh)
        return fail(HC_BAD_ARGUMENT, "hc_fetch_mesh needs a context, a body and a place for the mesh.");
    return with_body(context, body, [&](const eval::BodyReport &found) {
        if (found.mesh && chord == eval::SCREEN_CHORD && angle == eval::SCREEN_ANGLE) {
            *mesh = new OwnedMesh(*found.mesh);
            return HC_OK;
        }
        const auto made = eval::triangles_of(*found.solid, chord, angle);
        if (!made)
            return fail(made.failure().error == kernel::Error::bad_input ? HC_BAD_ARGUMENT : HC_NO_SHAPE,
                        made.failure().reason.c_str());
        *mesh = new OwnedMesh(**made);
        return HC_OK;
    });
}

hc_status hc_fetch_shape_mesh(const char *shape, double chord, double angle, const hc_mesh **mesh) {
    if (mesh)
        *mesh = nullptr;
    if (!shape || !mesh)
        return fail(HC_BAD_ARGUMENT, "hc_fetch_shape_mesh needs the key of a shape and a place for the mesh.");
    const auto key = eval::key_from(shape);
    if (!key)
        return fail(HC_BAD_ARGUMENT, "The key of a shape is 64 hexadecimal digits.");
    return run([&] {
        auto &cache = eval::shared_cache();
        const auto mesh_key = eval::Hasher().add("mesh").add(*key).add(chord).add(angle).key();
        if (const auto known = cache.find(mesh_key); known.mesh) {
            *mesh = new OwnedMesh(*known.mesh);
            return HC_OK;
        }
        const auto found = cache.find(*key);
        if (!found.solid)
            return fail(HC_NOT_FOUND, "The shape is no longer kept.");
        const auto made = eval::triangles_of(*found.solid, chord, angle);
        if (!made)
            return fail(made.failure().error == kernel::Error::bad_input ? HC_BAD_ARGUMENT : HC_NO_SHAPE, made.failure().reason.c_str());
        if (!found.solid->mesh)
            cache.keep(mesh_key, {{}, *made, {}});
        *mesh = new OwnedMesh(**made);
        return HC_OK;
    });
}

hc_status hc_measure_face(hc_context *context, const char *body, uint32_t face, hc_face *measured) {
    if (measured)
        *measured = {};
    if (!measured)
        return fail(HC_BAD_ARGUMENT, "hc_measure_face needs a place for the answer.");
    return with_body(context, body, [&](const eval::BodyReport &found) {
        const auto result = kernel::measure_face(found.solid->shape, face);
        if (!result)
            return fail_measuring(result.failure());
        *measured = {result->area, result->flat};
        return HC_OK;
    });
}

hc_status hc_measure_edge(hc_context *context, const char *body, uint32_t edge, double *length) {
    if (!length)
        return fail(HC_BAD_ARGUMENT, "hc_measure_edge needs a place for the length.");
    return with_body(context, body, [&](const eval::BodyReport &found) {
        const auto result = kernel::edge_length(found.solid->shape, edge);
        if (!result)
            return fail_measuring(result.failure());
        *length = *result;
        return HC_OK;
    });
}

hc_status hc_show_area(hc_context *context, double area, const char **text) {
    if (text)
        *text = nullptr;
    if (!context || !text || !std::isfinite(area))
        return fail(HC_BAD_ARGUMENT, "hc_show_area needs a context, a finite area and a place for the text.");
    if (!context->session)
        return no_document();
    return run([&] {
        context->area = core::show_area(area, core::display_of(*context->session->document().snapshot()));
        *text = context->area.c_str();
        return HC_OK;
    });
}

void hc_free_mesh(const hc_mesh *mesh) { delete static_cast<const OwnedMesh *>(mesh); }
