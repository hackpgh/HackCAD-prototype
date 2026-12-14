---
id: TC-2
title: Only what applies
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** a 3D print project with a box, and a test tool registered for edges only.
**When** nothing, then the top face, then an edge is selected.
**Then** the starting tools show first; the face shows Sketch, Push-pull, Hole, and Fillet and chamfer in this order of the project type, not the test tool; the edge shows Fillet and chamfer and the test tool, not Sketch; and while the face is selected, the test tool is disabled and gives "Select an edge first" as the reason, in its tooltip and to every other place that lists tools.
