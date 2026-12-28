/**
 * @file
 * The step of a part cut from a stock (R-WOOD-003): a box as thick as the stock, as long and wide as was typed. Where it lay on the
 * sheet is in the settings of its feature: `at`, the corner that its length and width start from, and `angle`, how far it is turned
 * about that corner. Its grain runs along its `length` or its `width`, so it turns with the part (R-WOOD-004 C3).
 *
 * The parts of a cabinet and of its drawers (model_cabinets.h) and a panel glued up from boards (R-WOOD-010) are boxes from a stock
 * too: they are made and checked by the same functions, but lie along the axes, as `along` and `up` say.
 * Only steps.cpp, which lists the types in registry(), the modules that read these parts and the tests use this.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/model.h"

#include <string>
#include <string_view>
#include <vector>

namespace eval::model_stock {

/** The box, of any step that is_cut(). */
kernel::Result<Solid> stock_cut(const Inputs &inputs);

/** Whether bodies that start with a step of a type are cut from the stock of their part. */
bool is_cut(std::string_view type);

/** Where a part from a stock lies: the corner that its sides start from, and their directions, of length 1. */
struct Lying {
    kernel::Vec3 corner, along, across, up;
};
Lying lying(const Step &step);
/** The point that lies so far along each of the three directions from the corner. */
kernel::Vec3 point_in(const Lying &lying, double along, double across, double up);

/** Puts the thickness of the stock of a part into the step and gives the stock; null, and a problem, when it has none. */
const core::Source *take_stock(Step &step, const core::Model &model, std::string_view part, const char *none);

/** Why a part does not come out of a stock with its length along the grain, naming the side; empty when it does, or can be turned without a grain. */
std::string too_large(double length, double width, const core::Source &stock, core::Units units);

/** Takes the thickness, for a board without a width the width too, from the stock of the part, and checks that the stock is large enough (C2, C4). */
void read_stock_cut(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Takes the sizes of a panel glued up from boards, how many it needs and how wide each is (R-WOOD-010 C1, C3). */
void read_glue_up(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** The type of the step of a part from a bar, plate, tube or angle of metal (R-MACH-001). */
inline constexpr const char *BAR = "stock_bar";

/** Takes the section of the metal that the part is from; a plate has the width that was typed (R-MACH-001 C3, C4). */
void read_stock_bar(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** The metal as long as its part: its exact section along X, from the corner at `at` upwards. Corners are sharp and tubes are open. */
kernel::Result<Solid> stock_bar(const Inputs &inputs);

/** The widths of the boards of a glue-up step, in mm, from its corner on. */
std::vector<double> boards_of(const Step &step);
/** The boards for a width: as few as there can be of one width that is not more than `board` (C1). */
std::vector<double> equal_boards(double width, double board);

/** `length` or `width`: the side of the part that the grain runs along, as picked, else that of the stock; empty for none. */
std::string grain_of(const core::Feature &feature, const core::Source *stock);

/** Why there is no part without a stock (R-WOOD-003 C7). */
inline constexpr const char *NO_STOCK = "Pick a stock first";
/** The same for a cabinet (R-WOOD-008), and for a panel from boards (R-WOOD-010). */
inline constexpr const char *NO_SHEET = "Pick a sheet stock first";
inline constexpr const char *NO_LUMBER = "Pick a lumber stock first";
/** The same for a part from metal (R-MACH-001), and for a part cut from a board or sheet while the stock is metal. */
inline constexpr const char *NO_METAL = "Pick a metal stock first";
inline constexpr const char *NOT_WOOD = "This stock is metal. Pick lumber or a sheet to cut from, or take a length of metal from the metal stock";
/** The least width of a board in a panel, in mm (R-WOOD-010 C3). */
inline constexpr double LEAST_BOARD = 25.4;

} // namespace eval::model_stock
