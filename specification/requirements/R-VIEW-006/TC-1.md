---
id: TC-1
title: A wall measured on screen
verifies: [C1, C2, C4]
---

Qt Test, shell.

**Given** a closed 40 × 40 × 40 mm box with a 2 mm wall, orthographic, at 10 px per mm.
**When** a section through the middle of the front plane is shown, and then a typed offset of 5 mm and "Flip".
**Then** the filled band is 20 ± 1 px wide on every side and hatched; the interior is empty; after the offset the plane is 5 mm further; and after Flip the other half shows.
