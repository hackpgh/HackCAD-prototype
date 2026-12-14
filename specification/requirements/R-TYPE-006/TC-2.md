---
id: TC-2
title: Only what applies
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** a 3D print project with a box, and a test tool registered for edges only.
**When** nothing, then the top face, then an edge is selected.
**Then** the starting tools show first; the face shows Sketch, Push-pull, Fillet and Hole, not the test tool; the edge shows Fillet and the test tool, not Sketch; and command search gives the test tool the line "Select an edge first" while the face is selected.
