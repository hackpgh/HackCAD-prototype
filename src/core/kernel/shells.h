/**
 * @file
 * Hollowing a body to a wall, in one layer or two (R-FEAT-013, R-FEAT-014), and leaning its faces for a mould (R-FEAT-015).
 * Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/history.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** How a body is hollowed. */
struct Hollow {
    std::vector<std::uint32_t> open; ///< The faces to leave open, from 1; none for a closed hollow (R-FEAT-013 C2).
    double wall = 0;                 ///< mm, at right angles to each face.
    bool outside = false;            ///< The wall grows outwards and the body becomes the hollow (R-FEAT-013 C1).
    double gap = 0;                  ///< Of two layers: the air between the wall and the liner, in mm (R-FEAT-014 C1).
    double liner = 0;                ///< Of two layers: the inner layer, in mm; 0 for one layer.
    int ribs = 0;                    ///< Of two layers: the ribs that hold the liner, 0 to 12 (R-FEAT-014 C2).
};

/**
 * What the faces of a hollow come from, as From::operand of a From::What::face, whose number is that of a face of the body.
 * A rib's faces are From::What::piece with the rib in From::operand, from 0, and its side in From::number, from 1.
 */
enum Hollowed : std::uint32_t {
    hollow_kept = 0,        ///< The face itself, kept or trimmed.
    hollow_wall = 1,        ///< The other side of the wall from it.
    hollow_rim = 2,         ///< The rim where the face was left open.
    hollow_liner_out = 3,   ///< The outer side of the liner, across the gap from it.
    hollow_liner_in = 4,    ///< The inner side of the liner.
    hollow_liner_rim = 5,   ///< The rim of the liner where the face was left open.
};

/** The most ribs (R-FEAT-014 C2). */
inline constexpr int MOST_RIBS = 12;

/**
 * Hollows a body. Ribs are as thick as the liner, evenly spaced along its longest side in the gap under the face opposite
 * the opening, the top of a closed body; with none the result holds two solids, the wall and the liner (R-FEAT-014 C3).
 * Failures: `wall_too_thick` when the wall does not fit, with the face of the thinnest place in Failure::part and the
 * largest wall that builds, rounded down to 0.1 mm, in Failure::value, found with at most 8 tries within 2 s (R-FEAT-013 C3,
 * R-HIST-010 C2, C3); `layers_do_not_fit` when wall, gap and liner do not fit, with their sum in Failure::value and the
 * face of the thinnest place in Failure::part (R-FEAT-014 C5).
 */
Result<Made> hollow(const Shape &shape, const Hollow &how);

/** How faces are leaned. */
struct Draft {
    std::vector<std::uint32_t> faces; ///< From 1.
    Plane neutral;                    ///< The faces keep their place where they cross it; its normal is the pull direction.
    double angle = 0;                 ///< Degrees, more than 0 and at most 45 (R-FEAT-015 C1).
};

/**
 * Leans faces about the line where they cross the neutral plane, so that the body gets smaller in the pull direction
 * (R-FEAT-015 C3); all other faces are kept (C4). The faces keep their numbers as From::What::face of operand 0.
 * `cannot_draft` names the first face that cannot lean in Failure::part.
 */
Result<Made> draft(const Shape &shape, const Draft &how);

/** The faces of `how` that cannot lean this way on their own, in their order (R-FEAT-015 C4). */
Result<std::vector<std::uint32_t>> undraftable(const Shape &shape, const Draft &how);

} // namespace kernel
