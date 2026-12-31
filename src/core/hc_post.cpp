/**
 * @file
 * The files of a job for the machine, through the C interface (R-CAM-023, R-CAM-024): taken from the document together with what the last
 * simulation proved, then checked and written on any thread. There is no argument that leaves out a check.
 */
#include "hackcad/hc_api.h"

#include "core/cam/job_key.h"
#include "core/cam/machine.h"
#include "core/cam/post.h"
#include "core/context.h"
#include "core/hc_simulation.h"
#include "core/hc_support.h"
#include "core/json.h"
#include "core/title.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using hc_support::fail;
using hc_support::run;

namespace cam = core::cam;

struct hc_post {
    std::shared_ptr<const core::Model> model;
    std::shared_ptr<const cam::Job> job;
    std::vector<cam::Machine> machines;
    std::optional<cam::Proof> proof;
    cam::Wish wish;
    std::optional<std::string> folder; ///< Nothing for a look at the files.
    cam::Existing existing = cam::Existing::ask;
    std::string report;
};

namespace {

std::string word(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *value = member ? member->as<std::string>() : nullptr;
    return value ? *value : std::string();
}

json::Value names(const std::vector<std::string> &all) {
    json::Array result;
    for (const auto &one : all)
        result.push_back({one});
    return {std::move(result)};
}

/** Puts the files into the folder and says what became of it. */
void save(const hc_post &taken, const cam::Posting &posting, json::Object &report) {
    std::vector<cam::NamedText> files;
    for (const auto &one : posting.files)
        files.push_back({.name = one.name, .text = one.text});
    const auto saved = cam::save_files(*taken.folder, std::move(files), posting.stem, taken.existing, disk::real());
    using State = cam::Saving::State;
    report.insert_or_assign("state", json::Value{std::string(saved.state == State::saved ? "saved" : saved.state == State::exists ? "exists" : "failed")});
    report.emplace("saved", names(saved.names));
    report.emplace("existing", names(saved.existing));
    report.emplace("problem", json::Value{saved.problem});
}

} // namespace

hc_status hc_take_post(hc_context *context, const char *request, const hc_simulation *simulated, hc_post **taken) {
    if (taken)
        *taken = nullptr;
    if (!context || !request || !taken)
        return fail(HC_BAD_ARGUMENT, "hc_take_post needs a context, a request and a place for the answer.");
    if (!context->session)
        return hc_support::no_document();
    return run([&] {
        json::Value given;
        if (const auto problem = hc_support::read_object(request, "post_request", given))
            return fail(HC_BAD_ARGUMENT, problem->c_str());
        const auto id = word(given, "job");
        auto result = std::make_unique<hc_post>();
        result->model = context->session->document().snapshot();
        const auto job = std::ranges::find_if(result->model->jobs, [&](const auto &one) { return one->id == id; });
        if (job == result->model->jobs.end())
            return fail(HC_NOT_FOUND, ("There is no job " + id + ".").c_str());
        result->job = *job;
        result->machines = cam::machines_in(given);
        if (simulated)
            result->proof = simulated->proof();
        result->wish = {.written = {.project = word(given, "project"), .date = word(given, "date"), .version = core::version()}, .dry_run = *given.member("dryRun")->as<bool>()};
        if (given.member("folder"))
            result->folder = word(given, "folder");
        const auto existing = word(given, "existing");
        result->existing = existing == "replace" ? cam::Existing::replace : existing == "rename" ? cam::Existing::rename : cam::Existing::ask;
        *taken = result.release();
        return HC_OK;
    });
}

hc_status hc_run_post(hc_post *taken, hc_stop stop, void *user, const char **report) {
    if (report)
        *report = nullptr;
    if (!taken || !report)
        return fail(HC_BAD_ARGUMENT, "hc_run_post needs what hc_take_post() took and a place for the answer.");
    return run([&] {
        const std::function<bool()> stopped = [&] { return stop && stop(user) != 0; };
        const auto posting = cam::post(*taken->model, *taken->job, taken->machines, taken->proof ? &*taken->proof : nullptr, taken->wish, stopped);
        auto answer = cam::to_json(posting, taken->model->units);
        auto &object = std::get<json::Object>(answer.content);
        const auto *machine = cam::find(taken->machines, taken->job->machine.id);
        if (machine)
            object.emplace("trialKey", json::Value{cam::trial_key_of(*machine)});
        if (!posting.stopped && posting.reasons.empty()) {
            object.emplace("postKey", json::Value{cam::post_key_of(*taken->job, taken->proof->key)});
            if (taken->folder)
                save(*taken, posting, object);
        }
        taken->report = json::write(answer);
        *report = taken->report.c_str();
        return HC_OK;
    });
}

void hc_free_post(hc_post *taken) { delete taken; }
