/**
 * @file
 * What the title block of a sheet says (A-DRW-1 P4, R-DRW-003 C1–C3): each cell filled from the model, or as the member typed it.
 */
#pragma once

#include "core/drawing/sheet.h"
#include "core/model.h"

#include <string>
#include <vector>

namespace core::drawing {

/** One cell of a title block. */
struct TitleCell {
    std::string cell;  ///< `part`, `material`, `scale`, `units`, `tolerance`, `drawnBy`, `date` or `sheet`.
    std::string label; ///< Such as `Material`.
    std::string text;  ///< What it says.
    bool typed = false; ///< Typed by the member: later changes of the model leave it (C3).
};

/** The cells a title block has, in their order. */
const std::vector<std::string> &title_cell_names();

/** The cells of the title block of a sheet of a model, which has the sheet. */
std::vector<TitleCell> title_cells(const Model &model, const Sheet &sheet);

} // namespace core::drawing
