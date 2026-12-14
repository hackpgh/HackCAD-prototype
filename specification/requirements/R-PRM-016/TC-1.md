---
id: TC-1
title: SRC-25, step 14
verifies: [C1, C2, C7, C10]
---

Framework: Qt Test.

**Given** the four bins, the part Baseplate with plate_x = 3 and plate_y = 2, and an empty folder.

**When** 3MF, bin-{units_x}x{units_y}x{units_h}, Include baseplate with baseplate-{plate_x}x{plate_y}, and Export.

**Then** the folder holds exactly bin-1x1x3.3mf, bin-2x1x3.3mf, bin-3x1x6.3mf, bin-3x2x6.3mf and baseplate-3x2.3mf; the body in bin-3x1x6.3mf is 125.5 × 41.5 mm; the project's hash is unchanged.
