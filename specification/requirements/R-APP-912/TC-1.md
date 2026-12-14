---
id: TC-1
title: The triangle limit holds
verifies: [C2]
---

**Given** a scene of 200 instances with 10,000 triangles each, 2,000,000 in all (off-screen renderer test).
**When** the camera orbits once in 120 frames.
**Then** the renderer's counter never exceeds 500,000 triangles in a frame, and every instance is drawn in every frame in which it is in view.
