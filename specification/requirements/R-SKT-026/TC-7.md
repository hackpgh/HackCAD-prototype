---
id: TC-7
title: An upright side, a pipe and a post
verifies: [C2, C9]
---

Framework: GoogleTest. In `projection.points_and_whole_faces` and `projection.other_forms`.

**Given** a box, seen from above, and a pipe that a bar runs through.

**When** an upright edge of the box, then all edges of one upright side, then the curve where bar and pipe meet are projected.

**Then** the upright edge is a point, the side adds one line and no second point, and the curve is a fixed spline.
