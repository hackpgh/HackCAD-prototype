/**
 * @file
 * How each view of a sheet looks at the bodies, also a section and a detail (R-DRW-006): where a section's plane lies, found from
 * the line across the view it was taken from, and what stays uncut.
 */
#pragma once

#include "core/drawing/dimensions.h"
#include "core/drawing/lines.h"
#include "core/drawing/sheet.h"
#include "core/drawing/shown.h"
#include "core/kernel/kernel.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {

/** How a view looks. */
struct Outlook {
    std::string kind; ///< That of the standard view it is or was taken from; `section` for a section and its details.
    kernel::Look look;
    std::optional<kernel::Plane> cut = {}; ///< As in Special.
    std::optional<Ring> ring = {};
    bool flat() const { return kind != "iso"; }
};

/** That of a view of a sheet. With the bodies its line or its circle is where the geometry it is on is now (C5), else where it was last. */
std::optional<Outlook> outlook_of(const Sheet &sheet, const SheetView &view, const Evaluated *bodies = nullptr);

/** How a section looks whose line lies in a view that looks so. */
Outlook section_of(const kernel::Look &from, const Taken &taken);

/** Where a section or a detail is taken now: each end that is on a corner or a round edge at the place of that, unless it is gone. `look` is that of the view it is taken from. */
Taken now_of(const Evaluated &bodies, const Sheet &sheet, const Taken &taken, const kernel::Look &look);

/** The way a section looks, in the view its line lies in; of length 1. */
kernel::Point2 looks_along(const Taken &taken);

/** The view that a section is in line with: the one it was taken from, when both have the same way to the right or up. */
std::optional<Parent> line_with(const Sheet &sheet, const SheetView &view);

/** A view of a sheet with the bodies it shows. */
struct Place {
    Gathered gathered;
    Outlook outlook;
    OnPaper paper;
    std::pair<kernel::Point2, kernel::Point2> box; ///< Of what it shows, in mm of the model: the lower left and the upper right corner.
    std::vector<bool> whole;                       ///< By body: a fastener or a shaft that the section leaves uncut (C7).
};

/** Nothing when the sheet has no such view or when it shows no body. */
std::optional<Place> place_in(const Evaluated &bodies, const Sheet &sheet, const std::string &kind);

/** The lines of a view that stands at a place. */
kernel::Result<std::shared_ptr<const ViewLines>> lines_of(const Place &place, const SheetView &view);

} // namespace core::drawing
