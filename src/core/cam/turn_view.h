/**
 * @file
 * How the blank is turned over before a setup, for the panel, the moving picture and the setup sheet (R-CAM-017, R-CAM-018).
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/json.h"
#include "core/model.h"

#include <cstddef>
#include <functional>

namespace core::cam {

/** The turn before a setup with its sentence, its picture and the check of its pins: `setup_turn` in the schema. */
json::Value turn_json(const Model &model, const Job &job, std::size_t setup, const Placed &placed, const std::function<bool()> &stop);

/** The view `setup_turn`: the same for a setup that is there, or for one that is only thought of, with new pins for it. */
json::Value setup_turn(const Model &model, const json::Value &args, const std::function<bool()> &stop);

} // namespace core::cam
