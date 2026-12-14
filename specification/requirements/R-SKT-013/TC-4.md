---
id: TC-4
title: Trim and extend
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** two lines crossing at (10,0), one from (0,0) to (30,0) and one from (10,−20) to (10,20), and a vertical line at x = 50.

**When** T is held and the mouse drags across (20,0); then, with Shift held as well, the remaining horizontal line is clicked near its right end.

**Then** the horizontal line ends at (10,0), and afterwards at (50,0).
