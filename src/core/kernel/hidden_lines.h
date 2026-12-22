/**
 * @file
 * Which edges of shapes a view sees and which lie behind faces (A-KERN-1 P4, R-DRW-002 C1). Part of the kernel adapter; no
 * Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/kernel/project.h"

#include <vector>

namespace kernel {

/** How a view looks at shapes from far away: along `direction`, from the eye into the scene, with `right` to the right on paper. */
struct Look {
    Vec3 direction;
    Vec3 right;
};

/** An edge as a view shows it, in the view's own x (to the right) and y (up), in mm. */
struct SeenEdge {
    Shadow shape;
    bool hidden = false; ///< Behind a face.
    bool smooth = false; ///< Between faces that meet without a crease, such as where a round starts (R-DRW-002 C3).
};

/** The axis of a round face as a view shows it (R-DRW-002 C4). */
struct RoundAxis {
    bool end_on = false; ///< Seen along the axis: a centre mark at `centre`; otherwise a centre line from `from` to `to`.
    Point2 centre;
    Point2 from, to;
    double radius = 0;
};

/** What a view sees of shapes. */
struct SeenShapes {
    std::vector<SeenEdge> edges;
    std::vector<RoundAxis> axes; ///< Of round faces that go at least half way round, seen along or across their axis.
};

/**
 * The visible and hidden edges of shapes, as seen along a direction; lines as lines, and circles and arcs as true circles and
 * arcs. Left out are the lines where a round face closes on itself, and smooth edges unless `smooth` asks for them. Bodies hide
 * each other. An outline of a round face, where it turns away from the eye, counts as an edge.
 */
Result<SeenShapes> hidden_lines(const std::vector<Shape> &shapes, const Look &look, bool smooth);

} // namespace kernel
