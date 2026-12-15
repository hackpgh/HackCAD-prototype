---
id: TC-8
title: The last side of an outline
verifies: [C1, C10]
---

Framework: GoogleTest, `SketchSuggest.the_last_side_closes_the_outline`.

**Given** three joined lines drawn nearly level, upright and level, at a scale of 10 pixels per mm.

**When** the fourth is drawn back to the start, where its ends are less than 1 mm out of line.

**Then** it is joined at both ends and vertical, and the outline has 4 free motions.
