/**
 * @file
 * The steps of a case around a board (R-ELEC-026): its base, which has the settings, and its lid, which follows the base.
 */
#pragma once

#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_enclosure {

void read_base(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
void read_lid(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
kernel::Result<Solid> base(const Inputs &inputs);
kernel::Result<Solid> lid(const Inputs &inputs);

} // namespace eval::model_enclosure
