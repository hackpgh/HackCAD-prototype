---
id: TC-1
title: The plane follows
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a box 100 × 60 × 10 with a sketch on its top face, holding a circle at sketch position (10, 5).

**When** the box's height becomes 20 and its length 140, with the near corner fixed at the origin.

**Then** the sketch origin is (70, 30, 20), and the circle's centre is still (10, 5) in the sketch and (80, 35, 20) in the project.
