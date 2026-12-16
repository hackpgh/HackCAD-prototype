/**
 * @file
 * What the top of a model looks like through it from below: the lines that the bottom view shows as ghosts (R-VIEW-004 C4). Knows
 * nothing of windows, input or graphics.
 */
#pragma once

#include "scene.h"
#include "vec.h"

#include <atomic>
#include <memory>
#include <vector>

namespace render {

/** Lines through points, each a piece of an edge of the model. */
using Lines = std::vector<std::vector<Vec3>>;

/** The edges of the features on the top that the model hides from below. They do not depend on where the camera is. */
struct Ghosts {
    Lines outlines; ///< Of what stands on the top, and of steps in it.
    Lines pockets;  ///< Of what goes into the top: the floors and the rims of pockets, slots and blind holes.

    /** Whether there is nothing to show. */
    bool empty() const { return outlines.empty() && pockets.empty(); }
};

/**
 * Finds the ghosts of a scene, seen straight along +Z. An edge counts when a face beside it looks up, so nothing on the bottom or on the
 * sides does. Only the parts of it that are hidden are there; one that lies on an edge that can be seen, such as the rim of a straight
 * through hole, is not hidden. Of edges right above each other the lowest is there. May take long for a large model: it is meant for a
 * thread of its own, and gives up with whatever it has once `cancelled` is true.
 */
Ghosts find_ghosts(const Scene &scene, const std::atomic<bool> &cancelled);

/**
 * Cuts lines into dashes of a length in millimetres with gaps between them, for a Layer; null when there are none. A very short line
 * stays whole. When there would be more than 20000 dashes, they are longer.
 */
std::shared_ptr<const Body> dashes(const Lines &lines, double dash, double gap);

} // namespace render
