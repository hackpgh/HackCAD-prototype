---
id: TC-1
title: Baseplate
verifies: [C1, C6]
---

GoogleTest.

**Given** a 42 × 42 × 5 mm cell, plate_x = 3, plate_y = 2, grid = 42.

**When** the body is repeated with Merge; then plate_x becomes 4; then the spacing becomes 50.

**Then** there is one body of 126 × 84 mm, then of 168 × 84 mm; with 50 mm there are 8 bodies and the notice "These bodies do not touch, so they stay separate.".

Test: `pattern_test` `a_baseplate_from_a_cell`; in the window `viewport_pattern_test` `aGridSaysHowMany` and `mergedCopiesThatStayApart`.
