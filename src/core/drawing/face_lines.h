/**
 * @file
 * Where a view of a sheet shows a face edge-on (R-DRW-010 C4): the visible line that a flat face is seen as, the outline of a round
 * one, or its circle when the view looks along its axis. Symbols that belong to a face stand on it or lead to it there.
 */
#pragma once

#include "core/drawing/dimensions.h"
#include "core/drawing/page.h"
#include "core/kernel/project.h"

#include <cstdint>
#include <string>
#include <vector>

namespace core::drawing {

/** A place on a face seen edge-on, on paper. */
struct Touch {
    kernel::Point2 at;
    kernel::Point2 out; ///< Where a symbol comes from: away from the material, and for a hole seen as a circle from outside that; of length 1.
    bool round = false;  ///< On a circle.
};

/** The places at which a symbol can touch a face, the best first; none where the view does not show the face edge-on. */
std::vector<Touch> touches(const Evaluated &evaluated, const Flat &view, const std::string &body, const std::vector<std::uint32_t> &faces);

/** The face of a body that is seen edge-on where a line of a view is, the nearest to the viewer; 0 for none. */
struct FaceAt {
    std::string body;
    std::uint32_t face = 0;
    kernel::Shadow line; ///< What of it can be picked, in mm of the model: a line, a circle or an arc.
};

/** The faces that a view shows edge-on and that can be picked there. */
std::vector<FaceAt> faces_edge_on(const Evaluated &evaluated, const Flat &view);

} // namespace core::drawing
