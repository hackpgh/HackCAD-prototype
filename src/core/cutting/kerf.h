/**
 * @file
 * Kerf compensation (R-XCH-012 C5, C6): a cut outline moves outward and a hole inward by half the kerf, so that the part comes out
 * at its true size. Straight lines and arcs stay straight lines and arcs; other curves become straight lines within CLOSE.
 */
#pragma once

#include "core/cutting/contours.h"

namespace core::cutting {

/** A contour after kerf compensation. */
struct Kerfed {
    Contour contour;
    bool vanished = false; ///< Some of it is gone: the contour is narrower than the cut somewhere.
    bool crosses = false;  ///< It crosses itself after the move.
    double width = 0;      ///< When it vanished or crosses: how wide the narrowest place is, in mm.
    bool troubled() const { return vanished || crosses; }
};

/**
 * Moves a closed contour by half of `kerf` to the right of its way, which is outward for an outline and inward for a hole; open
 * contours and a kerf of 0 stay as they are.
 */
Kerfed kerfed(const Contour &contour, double kerf);

} // namespace core::cutting
