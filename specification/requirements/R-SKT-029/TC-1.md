---
id: TC-1
title: Four candidates
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** two lines that meet at (0,0), one towards 0° and one towards 105°.

**When** both are clicked with D, and the mouse goes to the directions 50°, 140°, 230° and 320°.

**Then** the labels read 105°, 75°, 255° and 75°, and the bold one is the one at the mouse.
