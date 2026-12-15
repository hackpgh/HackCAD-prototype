---
id: TC-6
title: The origin
verifies: [C8]
---

Framework: GoogleTest, `SketchSuggest.the_origin_takes_a_point_that_no_other_point_does`.

**Given** an empty sketch at a scale of 10 pixels per mm.

**When** a line is drawn from (0.3, -0.2) to (20, 30), and another one to (0.3, 0.1).

**Then** the first line starts at (0, 0) with a lock, and the second is joined to it with a coincident constraint.
