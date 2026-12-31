/**
 * @file
 * What the C interface keeps of a simulation, and what of it counts when the job is posted (R-CAM-023 C1).
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/machine.h"
#include "core/cam/playback.h"
#include "core/cam/post_rules.h"
#include "core/cam/program.h"
#include "core/cam/stock_picture.h"
#include "core/model.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

struct hc_simulation {
    std::shared_ptr<const core::Model> model;
    std::shared_ptr<const core::cam::Job> job;
    std::vector<core::cam::Machine> machines;
    std::optional<core::cam::Program> program;
    std::shared_ptr<core::cam::Playback> playback; ///< Null until it was simulated.
    std::optional<core::cam::StockPicture> picture;
    core::cam::Proof proved;    ///< Of the last run, without the playback; empty unless it came to its end.
    std::string report, moment; ///< The texts that were given last.

    /** A copy for another thread, with a playback of its own. */
    core::cam::Proof proof() const {
        auto result = proved;
        if (playback)
            result.playback = *playback;
        return result;
    }
};
