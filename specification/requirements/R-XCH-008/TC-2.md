---
id: TC-2
title: Look and limits
verifies: [C4, C5, C6]
---

Qt Test, shell.

**Given** an imported mesh.
**When** it is displayed, moved by 10 mm, selected and given a fillet; and a sketch line is drawn to one of its corners.
**Then** it is grey at 40 ± 2 % opacity with a lock icon; it moves; the fillet is refused with "References can't be changed"; and the line ends exactly on the corner.
