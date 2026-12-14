---
id: TC-1
title: A box and a plate with a hole
verifies: [C1, C5]
---

GoogleTest.

**Given** an 80 × 40 mm rectangle, without and with a Ø10 circle in the middle.

**When** both are extruded by 10 mm.

**Then** the volumes are 32,000 mm³ and 31,214.602 mm³ (± 0.001), the bounding box is 80 × 40 × 10 mm, and the counts are 6 faces, 12 edges, 8 corners for the box and 7 faces for the plate.
