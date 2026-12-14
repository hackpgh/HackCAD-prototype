---
id: TC-2
title: Areas are counted and the bed is ignored
verifies: [C1, C2]
---

GoogleTest.

**Given** a table shape: a 60 × 60 × 5 top on four 10 × 10 × 20 legs,
**when** checked legs down, then top down,
**then** the first gives 1 area of 3200 mm² ± 1 % (60 × 60 less four legs) and the second 0 areas.
