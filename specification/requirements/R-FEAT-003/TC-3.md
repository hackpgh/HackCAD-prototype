---
id: TC-3
title: Steps and sketch add up
verifies: [C3, C4]
---

GoogleTest.

**Given** a box from a 40 × 30 mm sketch and a 20 mm extrude.

**When** the right side is pulled by 5 mm, then by 3 mm, and the sketch width is set to 50 mm.

**Then** the history has two push-pull steps; the box is 58 mm wide; the extrude still has 20 mm.
