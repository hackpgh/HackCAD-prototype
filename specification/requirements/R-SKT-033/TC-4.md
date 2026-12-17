---
id: TC-4
title: Hover
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** a rectangle with r_side = 8 on all four corners.

**When** one "= A" tag is hovered in Guided, and then "4X R8" in Standard.

**Then** the R8 pill and all three tags have the highlight state; then the tooltip reads "r_side = R8 mm".
