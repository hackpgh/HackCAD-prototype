---
id: TC-2
title: Label tab
verifies: [C1, C2]
---

GoogleTest.

**Given** a wall with a tab 12 mm deep and 1.2 mm thick, joined to a block below it as in the tutorial's bin.

**When** the lower edge is bevelled with 11 mm and 45°.

**Then** the new face makes 45.0° (± 0.01°) with the horizontal.

Test: `fillet_test` `chamfer.the_label_tab_slopes_at_the_angle`.
