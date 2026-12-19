---
id: TC-4
title: Framed until moved
verifies: [C9]
---

Qt Test, shell.

**Given** a new project in which a block 40 mm wide was made.
**When** its width changes to 400 mm; then the wheel is turned; then the width changes back. In a second new project with the same block, a step is chosen in the history bar, and the width then changes to 400 mm.
**Then** after the first change the view shows more than three times the height it did, so that the block fits; after the last the camera has not moved. In the second project, after the step was chosen the camera moves only as R-VIEW-017 says, and the change of width does not frame the whole model again.
