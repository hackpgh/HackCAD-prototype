/**
 * @file
 * What the view `sheet` says of sections and details besides their lines (R-DRW-006): their titles, the hatching of cut faces,
 * and on the view they were taken from the cutting line with its arrows, or the circle, with the letter.
 */
#pragma once

#include "core/drawing/sections.h"
#include "core/json.h"

#include <string>

namespace core::drawing {

/** Its label: "A-A" of a section, "Detail B, 1:2" of a detail (C3, C4); empty for another view. */
std::string title_of(const Sheet &sheet, const SheetView &view);

/** The hatching of the cut faces of a view on paper, by body (C2). */
json::Array cuts_json(const Place &place, const ViewLines &lines);

/** The cutting lines and the circles that a view of a sheet carries for the sections and details taken from it (C3). */
json::Array cuttings_json(const Evaluated &bodies, const Sheet &sheet, const std::string &kind, const Place &place);

} // namespace core::drawing
