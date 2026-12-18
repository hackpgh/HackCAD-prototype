---
id: TC-1
title: Volume and groups
verifies: [C1, C2]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box.

**When** its four vertical edges are rounded with 3 mm as group A; then the top loop is added as group B with 1 mm; then the same with the letters swapped.

**Then** the first volume is 23,845.487 mm³ (± 0.01) with 10 faces; the two results with both groups have equal volumes.

Test: `fillet_test` `groups_are_rounded_together_whatever_their_letters`.
