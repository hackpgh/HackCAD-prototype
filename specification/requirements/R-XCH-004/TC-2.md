---
id: TC-2
title: A coloured word on a face
verifies: [C3, C4]
---

GoogleTest, core.

**Given** a silver body in slot 1 with the raised word TOAST, whose faces are in slot 3 (black); until HackCAD has text, a block raised 0.6 mm stands for the word.
**When** it is exported for each slicer and read back.
**Then** there is one object; exactly the triangles of the word's faces carry slot 3 in that slicer's own form; and all others carry slot 1.
