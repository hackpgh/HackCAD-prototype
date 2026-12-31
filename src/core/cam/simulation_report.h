/**
 * @file
 * What a simulation found, as `simulation_report` and `simulation_moment` of hc_schema.json have it.
 */
#pragma once

#include "core/cam/playback.h"
#include "core/cam/program.h"
#include "core/cam/simulation.h"
#include "core/json.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {

/** The answer when there is no result, whatever the cause (R-CAM-020 C12). */
json::Value not_simulated(const std::string &reason);

/** @param key of the job, as key_of() gives it for the same model */
json::Value report_of(const Program &program, const Simulation &simulation, const std::string &key);

json::Value report_of(const Program &program, const std::vector<Step> &steps, const Moment &moment, double seconds, const std::vector<std::size_t> &tiles);

} // namespace core::cam
