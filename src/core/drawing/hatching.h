/**
 * @file
 * The hatching of the cut faces of a section on paper (R-DRW-006 C2): lines at 45 degrees, 3 mm apart at every scale, and the
 * other way for a body that touches one that is hatched so.
 */
#pragma once

#include "core/drawing/layout.h"
#include "core/drawing/lines.h"

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::drawing {

/** How far apart the lines are, on paper (mm). */
inline constexpr double HATCH_PITCH = 3;

/** The hatching of one body. */
struct Hatch {
    std::size_t body = 0; ///< As in CutFace.
    double angle = 45;    ///< In degrees: 45 or 135.
    std::vector<std::pair<kernel::Point2, kernel::Point2>> strokes; ///< On paper.
};

/** That of the cut faces of a view; only inside the circle of a detail. */
std::vector<Hatch> hatching_of(const std::vector<CutFace> &cuts, const OnPaper &paper, const std::optional<Ring> &ring);

} // namespace core::drawing
