/**
 * @file
 * The bed check (R-PRT-003, A-PRT-1): whether each body of a project fits the build volume of the chosen printer, as it
 * lies along the axes of the project or turned a quarter about Z, and by how much it is too large. The view `bed_check`.
 */
#pragma once

#include "core/json.h"
#include "core/queries.h"
#include "core/session.h"

#include <optional>
#include <vector>

namespace core::print {

/** The size of a box along x, y and z, in mm. */
struct Size {
    double x = 0, y = 0, z = 0;
};

/** How far a body is larger than the bed along one axis. */
struct Excess {
    char axis = 'x'; ///< `x`, `y` or `z`, of the bed.
    double by = 0;   ///< In mm, to 0.01.
};

/** What the check says of one body. */
struct BedFit {
    bool fits = false;
    bool turned = false;         ///< It fits, or is the least too large, turned a quarter about Z.
    std::vector<Excess> over;    ///< When it does not fit: each axis it is too large along, x first.
    bool fits_if_turned = false; ///< When it does not fit: it would, laid on another side.
};

/**
 * Checks a body's size against a build volume (R-PRT-003 C1, C2). Up to 0.01 mm over counts as a fit, for the rounding of
 * the numbers. When it fits neither as it lies nor turned about Z, the result is that of the way with the fewest axes over,
 * then the least over in all, as it lies when both are the same.
 */
BedFit check_bed(const Size &body, const Size &volume);

/** The bed of the chosen printer; nothing without one, or for a printer chosen before printers had a bed. */
std::optional<Size> bed_of(const Model &model);

/** The view `bed_check`: every body of the project with its size and whether it fits the chosen printer. */
json::Value read_bed_check(const Session &session, const json::Value &args);

/** The views of the module `print`. */
std::vector<NamedView> views();
/** Those of them that can be read apart. */
std::vector<ApartView> apart_views();

} // namespace core::print
