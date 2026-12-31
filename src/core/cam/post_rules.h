/**
 * @file
 * Everything that stands in the way of the files of a job, all at once (R-CAM-023). Nothing here can be switched off.
 */
#pragma once

#include "core/cam/gcode_course.h"
#include "core/cam/job.h"
#include "core/cam/playback.h"
#include "core/cam/program.h"
#include "core/cam/simulation.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** One reason why a job cannot be posted. */
struct Reason {
    std::string code = {};                  ///< `post_reason` in the schema.
    std::string text = {};                  ///< One plain sentence, or two with what to do.
    std::string setup = {}, operation = {}; ///< Their IDs, when it is about one.
    std::string value = {};                 ///< The value of the machine that it is about, as `blockers()` calls it.
    std::optional<double> moment = {};      ///< Of a finding, in seconds from the start of the simulation.
};

/** What the last simulation of a job proves: only for the job, the machine and the moves that it was made with. */
struct Proof {
    std::string key = {}, fingerprint = {};
    Simulation::Outcome outcome = Simulation::Outcome::not_simulated;
    std::vector<Finding> findings = {};
    std::vector<Remark> unknown = {};
    std::optional<Playback> playback = {}; ///< Its own copy, for a playback is for one thread.
};

/** A job on its way to files, with what was worked out for it anew. */
struct Checked {
    const Model &model;
    const Job &job;
    const Machine *machine = nullptr;
    const Planning &planning;
    const std::vector<Step> &steps; ///< None while there is no program.
    bool dry_run = true;
};

/**
 * All reasons against posting, those of the job first; the job can be posted only when there is none.
 * @param proof of the last simulation, or null
 */
std::vector<Reason> reasons_against(const Checked &checked, Proof *proof, const Stop &stop = &never_stop);

} // namespace core::cam
