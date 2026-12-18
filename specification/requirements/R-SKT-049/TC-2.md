---
id: TC-2
title: A size the others decide is placed as a reference
verifies: [C3, C5, C6]
---

Framework: Qt Test.

**Given** a 100 × 60 rectangle with the width 100 on its top edge and the height 60 on its left edge, both driving.

**When** the bottom edge is picked with the Dimension tool, the mouse is moved below it, and the click is made.

**Then** before the click the ghost is grey and reads "(100)" and the hint bar reads "The other sizes give 100 already, so this one would only measure"; after it a reference dimension (100) is added, no value field is open, the conflict card is not open, and every point is where it was.
