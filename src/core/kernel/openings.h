/**
 * @file
 * A body that fills an opening of another one: a diffuser (R-FEAT-033). No Open CASCADE here.
 */
#pragma once

#include "core/kernel/history.h"
#include "core/kernel/kernel.h"

#include <cstdint>

namespace kernel {

/** How an opening is filled (R-FEAT-033 C1). */
struct Fill {
    std::uint32_t edge = 0; ///< An edge of the body, from 1, that runs round the opening.
    double thickness = 0;   ///< mm, from the surface the opening is in towards the inside of the body.
    double inset = 0;       ///< mm the fill keeps from the sides of the opening, all round.
};

/**
 * A new solid in the opening that the edge runs round: it follows the surface the opening is in, flat or curved, down to
 * `thickness` below it, and keeps `inset` from the sides of the opening (R-FEAT-033 C1, C2). Its face on that surface comes
 * from From::What::start, the one below from From::What::end, and the sides from From::What::piece numbered from 1 in the order
 * of the side faces round the opening. `not_closed_opening` when the edge runs round no opening of a face, `nothing_left`
 * when the inset leaves nothing (C4), `bad_input` when the fill is thicker than the wall round the opening.
 */
Result<Made> filled_opening(const Shape &body, const Fill &how);

} // namespace kernel
