**Requirement.** Project copies edges into the sketch from any body in the project: a single edge, or all the edges of a face. They arrive at their true position, seen square to the sketch. Lines stay lines and circles stay circles; a tilted circle becomes an ellipse. Any other curve, such as a part of a tilted circle, becomes a spline through 17 points, which is close and not exact. An edge that is seen from its end becomes a point.

Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. The copy also changes when the source stays and the face that the sketch lies on moves. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Of a face, edges that lie above each other come once. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.

A cut made from the sketch often takes away the very edge the sketch holds on to. The link is not lost by that: the edge is looked for in the body as it was before the sketch (C10).

**Rationale.** SRC-27 sizes an end plate from a rail and a shelf from a motor this way: "the motor's own holes become the shelf's holes, so they line up by design."

**Verification.** Projected coordinates equal the exact projection before and after the source changes.

- TC-1 (GoogleTest): A motor's boss and holes.
- TC-2 (GoogleTest): Follow a change.
- TC-3 (GoogleTest): Fixed, and never free.
- TC-4 (GoogleTest): A projected hole is a hole.
- TC-5 (GoogleTest): Twice, and in a circle.
- TC-6 (GoogleTest): A tilted circle.
- TC-7 (GoogleTest): An upright side, a pipe and a post.
- TC-8 (GoogleTest): The sketch cuts its own edge away.
- TC-9 (GoogleTest): The plane moves, the source does not.
