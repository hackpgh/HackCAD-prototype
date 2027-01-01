/**
 * @file
 * Where lines and arcs cross each other, for the contours that keep a distance from something. Plain geometry, without the kernel.
 */
#pragma once

#include "core/cutting/pieces.h"

#include <vector>

namespace core::cam::crossings {

/** Ends this far apart are one point, in mm. */
inline constexpr double JOINT = 2e-4;

/** Where on an arc the angle of a direction lies, from 0 to 1 when the arc passes it; else outside of that. */
double share_of(const cutting::Piece &arc, cutting::Point way);

/** Adds where two lines or arcs cross, as shares of each; nothing for lines on one line and arcs around one centre. */
void cross_pieces(const cutting::Piece &a, const cutting::Piece &b, std::vector<double> &on_a, std::vector<double> &on_b);

/** The part of a line or an arc from one share of it to another. */
cutting::Piece part_of(const cutting::Piece &piece, double from, double to);

} // namespace core::cam::crossings
