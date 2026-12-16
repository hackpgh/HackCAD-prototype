---
id: TC-1
title: Label, marker and direction
verifies: [C1, C2, C3, C6]
---

Qt Test, shell, `viewport_bottom_test`: `labelAndMarksOnlyFromBelow`, and the other ways into and out of the view in `everyWayInAndOut`, `theWidgetTiltsItAway` and `withinOneDegree` (SRC-20#p13, step 11).

**Given** a 20 × 14 in plate with a 1 in hole 2 in from the left edge and 2 in from the front edge.
**When** the bottom face of the view cube is clicked, and then the view is orbited by 5°.
**Then** the label reads "Bottom (flipped on X)"; the hole is on the left half and the upper half of the screen; "FRONT" is at the upper edge and "BACK" at the lower one; and after the orbit all three are gone.
