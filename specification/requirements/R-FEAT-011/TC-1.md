---
id: TC-1
title: Three types
verifies: [C1, C2]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box and one 40 mm edge.

**When** it is bevelled by 2; by 2 and 4; by 3 at 30°.

**Then** the removed volumes are 80, 160 and 103.923 mm³ (± 0.01).

Test: `fillet_test` `chamfer.by_distance_two_distances_and_angle`.
