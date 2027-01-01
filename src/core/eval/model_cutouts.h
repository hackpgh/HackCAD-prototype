/**
 * @file
 * The step that cuts the openings for the controls or the ports of a board out of a shell (R-ELEC-027 C2, R-ELEC-028).
 */
#pragma once

#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_cutouts {

void read(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
kernel::Result<Solid> cut(const Inputs &inputs);

} // namespace eval::model_cutouts
