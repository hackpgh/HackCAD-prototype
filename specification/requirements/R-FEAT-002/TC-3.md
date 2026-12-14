---
id: TC-3
title: Operations
verifies: [C5, C6, C7]
---

GoogleTest.

**Given** a 40 × 40 × 10 mm block and a 20 × 10 mm region on its top, with one long side in line with the block's side.

**When** the region is extruded 5 mm up as Join, 5 mm down as Cut, through as Intersect, up as New body, and 5 mm up as Cut.

**Then** the volumes are 17,000, 15,000 and 2,000 mm³; New body gives two bodies of 16,000 and 1,000 mm³; the joined block has one merged side face; the last gives code touches_nothing.
