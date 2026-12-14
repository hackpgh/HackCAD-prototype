---
id: TC-2
title: Gridfinity set
verifies: [C4, C5]
---

GoogleTest.

**Given** an empty project, and one with grid = 50.

**When** the set is added to both; undo is used in the first.

**Then** the first has the four parameters, then none; the second keeps grid = 50, gets the other three, and grid is listed as kept.
