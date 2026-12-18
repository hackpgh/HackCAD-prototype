---
id: TC-6
title: Warnings
verifies: [C8]
---

Qt Test.

**Given** a 10 mm plate and the Hole tool with a depth of 12 mm.

**When** the top is clicked, then a second place is clicked and its X typed so that it lies beside the plate.

**Then** first "Breaks through the other side" in amber and OK is possible; then the ghost is red with "This hole misses the part" and OK is off.

Test: `viewport_hole_test` `breaksThroughOrMisses`, and in the core `hole_test` `breaks_through_or_misses`.
