/**
 * @file
 * What the commands that make a job have in common: its fields as they are sent, the checks of its blank and its first operations.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/json.h"
#include "core/model.h"
#include "core/commands.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace core::cam {

/** How far the machine moves, as whoever sends the command read it in its profile; what is missing there is not known (R-CAM-002 C7). */
Reach reach_in(const json::Value &args);

/** Refuses a blank that does not hold the part or that the machine cannot reach, and a zero beside it (R-CAM-002 C3 to C5). */
std::optional<Refusal> check_blank(const Model &model, const Job &job, const Reach &reach);

/** The fields of a job that `add_job` and `change_job` share. */
void take_job(Job &job, const json::Value &args);

/** What holds the blank; null when nobody has chosen it any more. */
void take_holding(Setup &setup, const json::Value &args);

Setup new_setup(Model &model, const Job &job);

/** Puts an operation where it belongs in the order of the cuts. */
void put_in_order(std::vector<Operation> &operations, Operation one);

/**
 * Adds what the shapes ask for in a setup and nothing cuts yet (R-CAM-009 C1, C2); how many that were.
 * @param wanted which of them; without it all
 */
std::size_t take_from_model(const Model &before, Model &after, Job &job, std::size_t place, const std::function<bool(const Operation &)> &wanted = {});

} // namespace core::cam
