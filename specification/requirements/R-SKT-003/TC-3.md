---
id: TC-3
title: Randomised drags stay stable
verifies: [C1, C3, C4]
---

Framework: GoogleTest.

**Given** twenty fixture sketches of 5 to 200 entities and a fixed random seed.

**When** 500 random drags of at most 5 mm per step are applied to each.

**Then** after every step all constraints are within tolerance and all coordinates are finite, and each arc keeps its direction and each closed shape its winding.
