---
id: TC-2
title: Same as and parameters
verifies: [C3]
---

GoogleTest.

**Given** groups A = r_top (12), B same as A, C = 4.

**When** r_top becomes 10; then A is set to the same as B.

**Then** A and B are 10 and C is 4; the second change is refused, naming A and B.

Test: `fillet_test` `a_group_takes_its_radius_from_another_or_a_parameter`.
