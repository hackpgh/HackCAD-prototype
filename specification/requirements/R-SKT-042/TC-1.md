---
id: TC-1
title: STOP
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** the built-in font and a height of 10.

**When** STOP is turned into outlines.

**Then** there are six closed outlines, of which the inner ones of O and P are holes, and the T is 10 high within 0.01.

Automated: core test `Text.stop_has_six_outlines_and_holes_in_o_and_p`.
