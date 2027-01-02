---
id: TC-6
title: A body follows a parameter
verifies: [C10]
---

Framework: GoogleTest.

**Given** a 100 × 60 rectangle whose width and height are parameters, all corners at 8, once Round and once Chamfer, and 10 mm extruded from it.

**When** the width is set to 140 and the height to 45, both are undone and done again, and the project is saved, opened and its width set to 80.

**Then** at each step the corners have the same arcs, lines and construction arcs, the region has the same name, and the volume of the body is that of the outline within 0.001 mm³.
