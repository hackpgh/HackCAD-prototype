---
id: TC-2
title: Hovering a glyph does the same, and the row lights
verifies: [C1, C4, C5]
---

Framework: Qt Test.

**Given** the sketch of TC-1 with the Constraints list open.

**When** the pointer rests on the ∥ glyph of the parallel rule.

**Then** the same layers as in TC-1 are drawn within 50 ms, the glyph is lit and the row "Top edge and bottom edge are parallel" has the hover background; the rule is not selected.
