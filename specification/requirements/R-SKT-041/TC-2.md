---
id: TC-2
title: Never part of it
verifies: [C1, C5, C10]
---

Framework: GoogleTest.

**Given** the same sketch, with the reference's window inside the board's outline.

**When** the regions are computed, and the sketch is exported as DXF.

**Then** there is no region for the window, the DXF holds no entity of the reference, and the reference's style is violet, dashed and labelled REF.
