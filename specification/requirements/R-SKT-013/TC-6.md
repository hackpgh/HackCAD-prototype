---
id: TC-6
title: What a trim leaves
verifies: [C8]
---

Framework: GoogleTest, `sketch_trim.the_middle_leaves_two_pieces_on_one_line` and `circles_become_arcs_and_whole_shapes_go`.

**Given** a horizontal line crossed by two others and joined to a third at its end, a circle crossed by a line, and a line that nothing crosses.

**When** the middle of the first line, the upper half of the circle and the last line are trimmed.

**Then** two pieces on one line are left, the second joined to what the line was joined to; the lower half of the circle is an arc with the same radius dimension; the last line is gone.
