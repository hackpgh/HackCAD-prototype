---
id: TC-3
title: Order of preference
verifies: [C2]
---

Framework: GoogleTest.

**Given** a line from (0,0) to (40,0) at a scale of 10 pixels per mm.

**When** new points are placed at (40.5, 0.3), (20.4, 0.2) and (10, 0.5).

**Then** the proposals are coincident with the end point, midpoint, and on curve.
