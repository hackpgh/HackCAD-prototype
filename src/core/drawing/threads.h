/**
 * @file
 * The simplified lines of threaded holes in a view (R-DRW-009 C4, ISO 6410): three quarters of a circle at the major diameter from
 * above, two lines along the thread from the side.
 */
#pragma once

#include "core/drawing/sections.h"
#include "core/drawing/sheet.h"
#include "core/json.h"

namespace core::drawing {

/** `threads` of a view of a sheet, on paper: thin where the thread is seen or cut open, dashed where it is hidden and the view shows that. */
json::Array threads_json(const Evaluated &evaluated, const Place &place, const SheetView &view);

} // namespace core::drawing
