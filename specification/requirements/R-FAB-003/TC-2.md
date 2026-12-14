---
id: TC-2
title: One group fails
verifies: [C4, C5]
---

GoogleTest.

**Given** the same project with an open contour on the laser body, and an existing `mill-stand` folder that also holds `notes.txt`,
**when** exported and the replacement confirmed,
**then** cut, print and electronics are written, laser is reported with "open contour", and `notes.txt` is still there; without the confirmation nothing is written.
