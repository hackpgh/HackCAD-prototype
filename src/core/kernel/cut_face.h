/**
 * @file
 * The edges of a flat face as a laser cutter sees them (R-XCH-010 C6, R-XCH-013 C4). Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/project.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** An edge of a flat face, laid on the face's plane. */
struct FaceEdge {
    /** As project() makes it, except that a curve has as many points as it needs to stay within 0.002 mm of the edge. */
    Shadow shadow;
    std::uint32_t edge = 0; ///< Its number in the shape.
    /** Of an inner loop whose walls end at a floor or a top that looks the same way as the face: a recess, such as engraved
        text, or a boss; not a hole through the part. */
    bool engraved = false;
};

/**
 * The edges of a flat face, on its plane as flat_face() gives it, so that it is seen from outside the part. `bad_input` for a face
 * that is not flat or not there.
 */
Result<std::vector<FaceEdge>> face_edges(const Shape &shape, std::uint32_t face, const Plane &plane);

} // namespace kernel
