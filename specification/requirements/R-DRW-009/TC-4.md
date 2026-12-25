---
id: TC-4
title: Slotted holes
verifies: [C6]
---

Framework: GoogleTest.

**Given** a plate with two equal through slots 5 mm wide and 20 mm long over all, and one slot 6 × 30 mm that is 4 mm deep.

**When** the model dimensions are imported, and the width of the pair is then changed to 6 mm.

**Then** the callouts read `2X 5 × 20 SLOT THRU` and `6 × 30 SLOT ↧4`, nothing about slots is in the list of what was not placed, and the first callout follows the change; the hole table names the same sizes.
