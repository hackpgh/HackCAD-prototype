---
id: TC-1
title: The four bins
verifies: [C1, C3, C5]
---

Framework: GoogleTest.

**Given** the Gridfinity bin with units_x = 2, units_y = 1, units_h = 3, dividers = 1, magnets = yes.

**When** the columns units_x, units_y, units_h, dividers and magnets are ticked, and the rows Screws 1,1,3,0 (quantity 2), Bits 2,1,3,1 (2), Drivers 3,1,6,0 (1) and Tools 3,2,6,2 (1) are added; the file is saved and reopened; each is evaluated.

**Then** the four rows are there; the outer sizes are 41.5 × 41.5, 83.5 × 41.5, 125.5 × 41.5 and 125.5 × 83.5 mm; the project's values are unchanged.
