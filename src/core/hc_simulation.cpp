/**
 * @file
 * The simulation of a job through the C interface (R-CAM-020, R-CAM-021): taking it, running it on any thread, and going to its moments.
 */
#include "hackcad/hc_api.h"

#include "core/cam/job_key.h"
#include "core/cam/machine.h"
#include "core/cam/playback.h"
#include "core/cam/program.h"
#include "core/cam/simulation_report.h"
#include "core/cam/stock_picture.h"
#include "core/context.h"
#include "core/hc_support.h"
#include "core/json.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using hc_support::fail;
using hc_support::run;

namespace cam = core::cam;

struct hc_simulation {
    std::shared_ptr<const core::Model> model;
    std::shared_ptr<const cam::Job> job;
    std::vector<cam::Machine> machines;
    std::optional<cam::Program> program;
    std::shared_ptr<cam::Playback> playback; ///< Null until it was simulated.
    std::optional<cam::StockPicture> picture;
    std::string report, moment; ///< The texts that were given last.
};

namespace {

/** Runs all of it; what goes wrong is no result, and never one without problems. */
json::Value simulate(hc_simulation &taken, const std::function<bool(double)> &tell) {
    bool stopped = false;
    double done = 0;
    const std::function<bool()> stop = [&] { return stopped = stopped || tell(done); };
    const auto *machine = cam::find(taken.machines, taken.job->machine.id);
    auto planned = cam::program_of(*taken.model, *taken.job, machine, cam::paths(), stop);
    if (planned.stopped || stop())
        return cam::not_simulated("The simulation was stopped.");
    if (!planned.program)
        return cam::not_simulated(planned.problem);
    const auto key = cam::key_of(*taken.model, *taken.job, machine, stop);
    const auto result = cam::simulate(*planned.program, {.progress = [&](double now) { done = now; }, .stop = stop});
    if (stopped)
        return cam::not_simulated("The simulation was stopped.");
    auto report = cam::report_of(*planned.program, result, key);
    if (result.outcome != cam::Simulation::Outcome::not_simulated) {
        taken.playback = result.playback;
        taken.program = std::move(planned.program);
    }
    return report;
}

} // namespace

hc_status hc_take_simulation(hc_context *context, const char *request, hc_simulation **taken) {
    if (taken)
        *taken = nullptr;
    if (!context || !request || !taken)
        return fail(HC_BAD_ARGUMENT, "hc_take_simulation needs a context, a request and a place for the answer.");
    if (!context->session)
        return hc_support::no_document();
    return run([&] {
        json::Value given;
        if (const auto problem = hc_support::read_object(request, "simulation_request", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        const auto &id = *given.member("job")->as<std::string>();
        auto model = context->session->document().snapshot();
        const auto job = std::ranges::find_if(model->jobs, [&](const auto &one) { return one->id == id; });
        if (job == model->jobs.end())
            return fail(HC_NOT_FOUND, ("There is no job " + id + ".").c_str());
        auto found = *job;
        *taken = new hc_simulation{std::move(model), std::move(found), cam::machines_in(given), {}, {}, {}, {}, {}};
        return HC_OK;
    });
}

hc_status hc_run_simulation(hc_simulation *taken, hc_simulation_progress progress, void *user, const char **report) {
    if (report)
        *report = nullptr;
    if (!taken || !report)
        return fail(HC_BAD_ARGUMENT, "hc_run_simulation needs what hc_take_simulation() took and a place for the answer.");
    return run([&] {
        taken->playback.reset();
        taken->picture.reset();
        json::Value result;
        try {
            result = simulate(*taken, [&](double done) { return progress && progress(user, done) != 0; });
        } catch (const std::bad_alloc &) {
            result = cam::not_simulated("There is not enough memory to simulate this job.");
        } catch (const std::exception &error) {
            result = cam::not_simulated(std::string("The simulation failed: ") + error.what());
        }
        taken->report = json::write(result);
        *report = taken->report.c_str();
        return HC_OK;
    });
}

hc_status hc_seek_simulation(hc_simulation *taken, double seconds, const char **moment) {
    if (moment)
        *moment = nullptr;
    if (!taken || !moment || !std::isfinite(seconds))
        return fail(HC_BAD_ARGUMENT, "hc_seek_simulation needs what hc_take_simulation() took, a finite time and a place for the answer.");
    if (!taken->playback)
        return fail(HC_NOT_FOUND, "This job was not simulated.");
    return run([&] {
        if (!taken->picture)
            taken->picture.emplace(taken->playback->at(-1).stock);
        auto now = taken->playback->at(seconds);
        const auto tiles = taken->picture->show(std::move(now.stock));
        taken->moment = json::write(cam::report_of(*taken->program, taken->playback->steps(), now, seconds, tiles));
        *moment = taken->moment.c_str();
        return HC_OK;
    });
}

hc_status hc_simulation_tile(hc_simulation *taken, uint32_t tile, hc_mesh **mesh) {
    if (mesh)
        *mesh = nullptr;
    if (!taken || !mesh)
        return fail(HC_BAD_ARGUMENT, "hc_simulation_tile needs what hc_take_simulation() took and a place for the mesh.");
    if (!taken->picture || tile >= taken->picture->tiles())
        return fail(HC_NOT_FOUND, "There is no such tile. Call hc_seek_simulation() first.");
    return run([&] {
        *mesh = new hc_support::OwnedMesh(taken->picture->tile(tile));
        return HC_OK;
    });
}

void hc_free_simulation(hc_simulation *taken) { delete taken; }
