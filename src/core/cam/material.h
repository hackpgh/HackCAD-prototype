/**
 * @file
 * What a job is cut from (R-CAM-007): the material that a member chose for it, or the one of its stock. Feeds and speeds go by it.
 */
#pragma once

#include "core/cam/job.h"
#include "core/eval/plan.h"
#include "core/model.h"

#include <string>
#include <string_view>

namespace core::cam {

/** A material that bits have numbers for. */
struct Material {
    std::string id = {};    ///< One of MATERIALS; empty when nothing says it.
    bool sheet = false;     ///< Whether it is sheet goods, whose faces splinter (R-CAM-006 C3).
    std::string stock = {}; ///< The name of the stock that says it; empty when a member chose the material.
};

/** The material that a stock counts as, such as `hardwood` for oak; empty for one that no bit has numbers for. */
std::string material_named(std::string_view name);

/** The material of a job: its own, else that of the stock it is cut from, else that of the part. */
Material material_of(const Model &model, const eval::Plan &plan, const Job &job);

} // namespace core::cam
