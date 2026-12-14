---
id: TC-4
title: Framed until moved
verifies: [C9]
---

Qt Test, shell.

**Given** a new project in which a block 40 mm wide was made.
**When** its width changes to 400 mm; then the wheel is turned; then the width changes back.
**Then** after the first change the view shows more than three times the height it did, so that the block fits; after the last the camera has not moved.
