---
id: TC-2
title: The edit is kept when a step breaks
verifies: [C3, C4, C5]
---

Qt Test.

**Given** the part of TC-1 with a 40 × 30 mm sketch, a fillet of 1 mm and a wall of 4 mm, with Extrude 3 placed after the shell and joined.

**When** the width in the sketch is typed as 6 mm.

**Then** the sketch is 6 mm wide; a spinner is shown on the chips; then Shell 1 is red with the reason, and undo brings the width back to 40 mm and the chip to normal.
