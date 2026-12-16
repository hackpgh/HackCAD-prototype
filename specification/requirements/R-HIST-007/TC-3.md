---
id: TC-3
title: The Gridfinity bin
verifies: [C1, C2]
---

GoogleTest `corpus.the_gridfinity_bin_is_all_right` corpus run.

**Given** the tutorial model of the bin, saved after each supported step, with the edits grid 42 → 50, wall 1.2 → 2, units_x 2 → 3, units_h 3 → 6 and r_cell 4 → 2.

**When** each edit is applied to each saved model.

**Then** no reference is wrong, every reference is right, and the lip lies on the outer top edge at the new height each time.
