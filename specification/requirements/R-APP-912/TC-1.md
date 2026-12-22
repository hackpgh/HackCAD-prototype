---
id: TC-1
title: The triangle limit holds
verifies: [C2]
---

**Given** a scene of 200 balls with 10,000 triangles each, 2,000,000 in all, in an off-screen 3D view of 1920 × 1080 (Qt Test `viewport_detail_test`; `scene_tests` checks the same on the renderer's choice alone).
**When** the camera orbits in 120 frames of 3°, turning up and down by a quarter of a degree.
**Then** the renderer's counter never exceeds 500,000 triangles in a frame, and every ball is drawn in every frame in which it is in view.
