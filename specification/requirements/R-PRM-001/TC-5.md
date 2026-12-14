---
id: TC-5
title: Ten Gridfinity values in two groups
verifies: [C4, C9]
---

Framework: GoogleTest.

**Given** an empty project.

**When** grid = 42 and unit_h = 7 are added in the group System, and units_x = 2, units_y = 1, units_h = 3, wall = 1.2, dividers = 1, magnets = yes, plate_x = 3 and plate_y = 2 in the group Bin; the file is saved and reopened; undo runs once in the first session.

**Then** there are ten parameters in two groups in that order, with magnets as yes/no; after the undo there are nine.
