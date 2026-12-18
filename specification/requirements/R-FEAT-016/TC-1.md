---
id: TC-1
title: Values by type
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an 80 × 40 × 10 mm block.

**When** single holes are made: M3 Simple Through; M5 Tapped 8 deep; M3 Heat-set insert; M3 Counterbore for a socket head.

**Then** the bores are Ø3.4, Ø4.2 and the insert's table value; the first removes 90.792 mm³ (± 0.001); the tapped hole has a 118° point below 8 mm; the counterbore takes the head completely.

Test: `hole_test` `sizes_from_the_library`.
