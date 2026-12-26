/**
 * @file
 * The step of a part cut from a stock (R-WOOD-003): a box as thick as the stock, as long and wide as was typed. Where it lay on the
 * sheet is in the settings of its feature: `at`, the corner that its length and width start from, and `angle`, how far it is turned
 * about that corner. Its grain runs along its `length` or its `width`, so it turns with the part (R-WOOD-004 C3).
 * Only steps.cpp, which lists the type in registry(), the module stock_cuts and the tests use this.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/model.h"

#include <string>
#include <string_view>

namespace eval::model_stock {

/** The box. */
kernel::Result<Solid> stock_cut(const Inputs &inputs);

/** Takes the thickness, for a board without a width the width too, from the stock of the part, and checks that the stock is large enough (C2, C4). */
void read_stock_cut(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** `length` or `width`: the side of the part that the grain runs along, as picked, else that of the stock; empty for none. */
std::string grain_of(const core::Feature &feature, const core::Source *stock);

/** Why there is no part without a stock (R-WOOD-003 C7). */
inline constexpr const char *NO_STOCK = "Pick a stock first";

} // namespace eval::model_stock
