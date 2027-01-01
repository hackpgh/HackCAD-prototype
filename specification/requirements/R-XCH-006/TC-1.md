---
id: TC-1
title: Units and editing
verifies: [C1, C3, C4]
---

GoogleTest, core.

**Given** a STEP file of a 1 × 2 × 3 in block that declares inches, and a project in mm.
**When** it is imported, a 5 mm hole is cut through the 1 in direction, the project is saved, the STEP file is deleted, the project is reopened, and Undo runs twice in the original session.
**Then** the block measures 25.4 × 50.8 × 76.2 mm; the volume drops by 498.7 mm³ within 0.1; the reopened project has the same volume; and after the two undos the document equals the empty one.

**Given** the same block in a file whose inch and degree units name no dimensions (`NAMED_UNIT(*)`).
**When** it is read.
**Then** it has the same size; with no factor in the unit either, the file is refused as damaged.
