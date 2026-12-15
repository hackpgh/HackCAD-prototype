---
id: TC-7
title: Through a point
verifies: [C9]
---

Framework: GoogleTest, `SketchSuggest.circles_and_arcs_go_through_points`.

**Given** a point at (30, 0) at a scale of 10 pixels per mm.

**When** a circle is drawn through (29.5, 0.2) and a three-point arc by way of (29.6, 0.1).

**Then** each gets one on curve constraint with the point.
