/**
 * @file
 * The parts list, which the window shows as the bill of materials (R-LIB-004 C2, R-ASM-010): everything that is made or bought for
 * the project, worked out from the model each time and never kept. The views `parts_list` and `parts_list_csv` of the module `library`.
 *
 * Once something is placed in the assembly, the placings say how often a part is needed, through all sub-assemblies; until then each
 * part of the project is needed once. A part of the library is counted with every copy that a pattern or a mirror makes (R-LIB-015 C3),
 * by part, size, process and the settings that shape it (C6). A body that a member drew is counted by name, size and material, each
 * separate solid once. References are left out, and so is what is placed as one.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>
#include <string>
#include <vector>

namespace core::library_commands {

/** What is bought of an open belt for each part of its length: 5 % more, to clamp its ends (R-MOT-006 C2). */
inline constexpr double SPARE = 1.05;
/** The length to buy for an open belt, in mm: with SPARE, rounded up to the next 50 mm (R-MOT-006 C2). */
double length_to_buy(double length);

/** `view:parts_list` in the schema: the lines by process, what is cut from each stock, and what is not counted. */
json::Value parts_list(const Model &model, const std::function<bool()> &stop = [] { return false; });

/** The same lines as a CSV file (R-ASM-010 C7, C8): UTF-8, a header, and lines that end with CR LF. */
std::string parts_list_csv(const Model &model, const std::function<bool()> &stop = [] { return false; });

std::vector<NamedView> parts_list_views();
/** Both can be read apart: what is drawn is measured. */
std::vector<ApartView> parts_list_apart_views();

} // namespace core::library_commands
