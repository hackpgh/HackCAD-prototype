---
id: TC-1
title: A spline goes through its points
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** the points (0,0), (20,15), (45,10), (70,30).

**When** a spline is made through them and sampled at 1000 places.

**Then** it passes within 1e-6 mm of each point, and the curvature on the two sides of each inner point differs by less than 1e-6 per mm.
