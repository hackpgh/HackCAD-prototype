---
id: TC-2
title: Upright and mitred
verifies: [C2, C3]
---

GoogleTest.

**Given** a 4 × 2 mm rectangle and an L-shaped path of two 30 mm lines in the horizontal plane, and a path that climbs at 45°.

**When** both are swept, the second with Keep upright.

**Then** the L has one mitred corner, is closed, and has a volume of 480 mm³ (± 0.5); on the climbing path every section keeps its vertical direction.
