/**
 * @file
 * From what a toolpath, a simulation and the files of a job were made: another key as soon as any of it differs (R-CAM-003 C6, R-CAM-020 C11).
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/machine.h"
#include "core/cam/material.h"
#include "core/cam/placement.h"
#include "core/cam/remaining.h"
#include "core/cam/simulation.h"

#include <string>
#include <vector>

namespace core::cam {

/** The blanks that the setups of a job begin with; none without a place for the blank. */
std::vector<Remaining> blanks_of(const Model &model, const Job &job, const Placed &placed, const Stop &stop);

/** The key of a job. Names, the numbers of bits and a confirmed grip are none of it. */
std::string key_of(Job job, const Placed &placed, const std::vector<Remaining> &left, const Machine *machine, const Material &material);
/** The same, worked out from the project. */
std::string key_of(const Model &model, const Job &job, const Machine *machine, const Stop &stop);

/** The key of the files of a job: also another one when a bit gets another number or name, which its files say (R-CAM-008 C9). */
std::string post_key_of(const Job &job, const std::string &key);

/** What of a machine decides where a file moves it: after any of it changed, the first file is one for a dry run again (R-CAM-027 C9). */
std::string trial_key_of(const Machine &machine);

/** The key of a job together with every move that was worked out for it. */
std::string fingerprint_of(const std::string &key, const Program &program);

} // namespace core::cam
