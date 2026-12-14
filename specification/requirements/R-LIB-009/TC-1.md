---
id: TC-1
title: The storage bin
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** the bin with units_x, units_y, units_h, dividers and label open, grid and unit_h locked, in a project that also contains a baseplate.

**When** it is published twice.

**Then** the file has no baseplate; it lists five open and two locked settings; the versions are 1 and 2.
