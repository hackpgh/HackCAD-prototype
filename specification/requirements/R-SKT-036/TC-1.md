---
id: TC-1
title: 60 on a side of 105
verifies: [C1, C2, C3, C4]
---

Framework: Qt Test.

**Given** a 240 × 105 rectangle with all corners at 12.

**When** 60 is typed; then "Largest that fits" is clicked.

**Then** the field says "Too large: the corners take more than their side", the four corners and the two 105 sides are marked red, the button reads "Largest that fits: 52.5" and the radii are still 12; after the click they are 52.5, nothing is marked and the button is gone.
