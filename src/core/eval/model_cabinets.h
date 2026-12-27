/**
 * @file
 * The steps of a cabinet and its drawers (R-WOOD-008, R-WOOD-009). The first part, the left side or the front of the first drawer,
 * has the step with the settings (`cabinet`, `drawers`); every other part has a `panel` that names it in `of` and says what it is
 * in `role`. A step finds its place from the settings and from the real thickness of all the parts, so one that changes moves the others.
 * Only steps.cpp, which lists the types in registry(), the module cabinets and the tests use this.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/features/cabinet.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <string_view>

namespace eval::model_cabinets {

void read_cabinet(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
void read_panel(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
void read_drawers(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
void read_slides(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** The two slides of a drawer, one body that is bought. */
kernel::Result<Solid> slides(const Inputs &inputs);

/** A cabinet, or drawers, as the steps of a plan say them; nothing when there is no such step. */
std::optional<features::cabinet::Cabinet> cabinet_in(const Plan &plan, std::string_view id);
std::optional<features::cabinet::Drawers> drawers_in(const Plan &plan, std::string_view id);

/** What a step says is wrong, with the setting to blame: into references["field"] and values["smallest"] beside the problem. */
void refuse(Step &step, const features::cabinet::Problem &problem);

} // namespace eval::model_cabinets
