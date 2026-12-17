---
id: TC-2
title: Router table slots
verifies: [C2, C3, C4]
---

Qt Test.

**Given** a block 40 × 20 × 10 mm with a sketch on its top of two round slots of radius 3 mm.

**When** one slot is clicked after E, Yes clicked, Cut chosen, −3/8 in typed and Enter pressed; later the other slot is given a radius of 4 mm.

**Then** the card reads "Select the matching one too?"; both slots are 3/8 in deep in one step; after the change both are still cut, the second at its new size. A second run without an answer, typing at once, closes the card and extrudes one slot.
