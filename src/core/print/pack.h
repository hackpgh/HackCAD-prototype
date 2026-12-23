/**
 * @file
 * Packing bodies on plates (R-PRT-008, A-PRT-1): footprints in, places out. Nothing here knows the document: plates.cpp gives
 * it the bodies as they lie and the bed of the printer.
 */
#pragma once

#include "core/print/bed_check.h"

#include <string>
#include <vector>

namespace core::print {

/** The space between bodies and to the edge of the bed, mm (C1). */
inline constexpr double PLATE_GAP = 5;

/** One copy of a body as it lies, to be placed. */
struct Piece {
    std::string body;
    int copy = 1;      ///< From 1 to its quantity.
    Size size;         ///< Of the box around it as it lies, before any turn about Z.
    std::string group; ///< Bodies of different groups never share a plate (C3, C4).
};

/** Where a piece lies: the corner of its box nearest the origin of the bed. */
struct Placed {
    std::string body;
    int copy = 1;
    double x = 0, y = 0;
    bool turned = false; ///< A quarter turn about Z, so that its box is size.y wide and size.x deep.
    double width = 0, depth = 0;
};

/** One plate. */
struct Plate {
    std::string group;
    double edge = PLATE_GAP; ///< Less for a body that fits only without the whole edge (C2).
    std::vector<Placed> placed;
};

/** A body left off the plates and why (C8). */
struct LeftOff {
    std::string body;
    BedFit fit;
};

/** What packing gave. */
struct Packing {
    std::vector<Plate> plates; ///< By group, in the order of the groups' names.
    std::vector<LeftOff> left_off;
};

/**
 * Packs pieces on plates of a bed (C1 to C8): larger ones first, each on the first plate of its group where it fits, by the
 * free rectangles that are left (MaxRects, best short side fit), turned a quarter about Z where that fits better; a new plate
 * only when none fits. The same pieces give the same plates. A piece that fits only without the whole edge gets a plate of
 * its own, in the middle. A copy of a body that fails the bed check is listed once.
 */
Packing pack(std::vector<Piece> pieces, const Size &bed);

} // namespace core::print
