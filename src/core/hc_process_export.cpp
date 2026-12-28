/**
 * @file
 * Export by process through the C interface (R-FAB-003): the groups taken, planned, and written into a folder for each process.
 */
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/exchange/by_process.h"
#include "core/exchange/shapes.h"
#include "core/hc_support.h"
#include "core/json.h"
#include "core/plans/plans.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using hc_support::fail;
using hc_support::read_object;
using hc_support::run;

namespace exchange = core::exchange;

/** The groups as they were taken, and their files once they are planned. */
struct hc_process_export {
    exchange::ProcessJob job;
    std::optional<std::vector<exchange::ProcessPlan>> plan;
    std::string report; ///< The text that was given last.
};

namespace {

exchange::Stopped asking(hc_stop stop, void *user) {
    return [stop, user] { return stop && stop(user) != 0; };
}

/** Plans the files when that was not done yet; false when it was stopped. */
bool planned(hc_process_export &taken, const exchange::Stopped &stopped) {
    if (!taken.plan)
        taken.plan = exchange::plan_by_process(taken.job, exchange::built_in_makers(), stopped);
    return taken.plan.has_value();
}

} // namespace

hc_status hc_take_process_export(hc_context *context, const char *request, hc_process_export **taken) {
    if (taken)
        *taken = nullptr;
    if (!context || !request || !taken)
        return fail(HC_BAD_ARGUMENT, "hc_take_process_export needs a context, a request and a place for the answer.");
    if (!context->session)
        return hc_support::no_document();
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(request, "process_export_request", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        if (context->worker.busy() || context->worker.has_news() || context->rebuild_waits)
            return fail(HC_BUSY, "The model is still being rebuilt.");
        const auto *slicer = given.member("slicer");
        const auto chosen = slicer ? exchange::slicer_named(*slicer->as<std::string>()) : std::nullopt;
        *taken = new hc_process_export{exchange::take_by_process(context->session->document().snapshot(), context->worker.shown().get(),
                                                                 *given.member("project")->as<std::string>(),
                                                                 *exchange::find_quality(*given.member("quality")->as<std::string>()),
                                                                 chosen.value_or(exchange::Slicer::prusa)),
                                       {},
                                       {}};
        return HC_OK;
    });
}

hc_status hc_plan_process_export(hc_process_export *taken, hc_stop stop, void *user, const char **groups) {
    if (groups)
        *groups = nullptr;
    if (!taken || !groups)
        return fail(HC_BAD_ARGUMENT, "hc_plan_process_export needs what hc_take_process_export() took and a place for the answer.");
    return run([&] {
        if (!planned(*taken, asking(stop, user)))
            return fail(HC_STOPPED, "The export was not wanted any more.");
        taken->report = json::write(exchange::to_json(taken->job, *taken->plan));
        *groups = taken->report.c_str();
        return HC_OK;
    });
}

hc_status hc_write_process_export(hc_process_export *taken, const char *options, hc_stop stop, void *user, const char **groups) {
    if (groups)
        *groups = nullptr;
    if (!taken || !options || !groups)
        return fail(HC_BAD_ARGUMENT, "hc_write_process_export needs what hc_take_process_export() took, the options and a place for the answer.");
    return run([&] {
        json::Value given;
        if (const auto problem = read_object(options, "process_export_options", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        const auto stopped = asking(stop, user);
        if (!planned(*taken, stopped))
            return fail(HC_STOPPED, "The export was stopped.");
        const auto end = exchange::write_by_process(taken->job, *taken->plan, *given.member("folder")->as<std::string>(),
                                                    *given.member("existing")->as<std::string>() == "replace", stopped);
        if (end.stopped)
            return fail(HC_STOPPED, "The export was stopped.");
        if (end.exists)
            return fail(HC_BAD_FILE, "The folder is there already.");
        taken->report = json::write(exchange::to_json(taken->job, end.groups));
        *groups = taken->report.c_str();
        return HC_OK;
    });
}

hc_status hc_process_export_plans(hc_process_export *taken, hc_stop stop, void *user, const char **plans) {
    if (plans)
        *plans = nullptr;
    if (!taken || !plans)
        return fail(HC_BAD_ARGUMENT, "hc_process_export_plans needs what hc_take_process_export() took and a place for the answer.");
    return run([&] {
        const auto read = plans::apart_views().front().read(*taken->job.model, {json::Object{{"project", {taken->job.project}}}}, asking(stop, user));
        if (read.member("stopped"))
            return fail(HC_STOPPED, "The export was not wanted any more.");
        taken->report = json::write(read);
        *plans = taken->report.c_str();
        return HC_OK;
    });
}

hc_status hc_give_process_export_plans(hc_process_export *taken, const void *bytes, size_t size) {
    if (!taken || (!bytes && size > 0))
        return fail(HC_BAD_ARGUMENT, "hc_give_process_export_plans needs what hc_take_process_export() took, and the bytes.");
    return run([&] {
        *taken->job.plans = size > 0 ? std::string(static_cast<const char *>(bytes), size) : std::string();
        return HC_OK;
    });
}

void hc_free_process_export(hc_process_export *taken) { delete taken; }
