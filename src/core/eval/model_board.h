/**
 * @file
 * The steps of a circuit board (R-ELEC-011 C2 to C5): `board` makes the solid of a milled board, `board_component` the body of one
 * part on it. Both read the layout, so they follow it after each change. Only steps.cpp and the tests use this.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/kernel/motion.h"

#include <string_view>

namespace eval::model_board {

/** The board with its holes. */
kernel::Result<Solid> board(const Inputs &inputs);
void read_board(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** A component: the body of its library part, or its outline as high as it is typed, or 1 mm when nobody knows how high it is. */
kernel::Result<Solid> component(const Inputs &inputs);
void read_component(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);
/** From the frame of the library part of a component to where the component stands in the part that has the board. */
kernel::Motion place_of(const Step &step);
/** A body of its own, called as its step is. */
void place_component(Plan &plan, Step step, std::string_view part);

/** A board typed from measurements, a reference (R-ELEC-025). */
kernel::Result<Solid> reference_board(const Inputs &inputs);
void read_reference_board(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** A board that is milled, from imported layers: as reference_board() makes it, but it is a part (R-CAM-035 C1). */
void read_milled_board(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** A plate that carries finished boards, which is printed (R-ELEC-024). */
kernel::Result<Solid> mounting_plate(const Inputs &inputs);
void read_mounting_plate(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_board
