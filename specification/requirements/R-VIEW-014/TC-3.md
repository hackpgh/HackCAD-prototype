---
id: TC-3
title: Balls turn to the axis views
verifies: [C6]
---

Qt Test, shell.

**Given** the box in a tilted view after a drag on the axis widget.
**When** each of the six balls is clicked in turn with time to settle.
**Then** the view direction is along the matching axis within 0.01°, upright, the same as keys 3, 7, 1, 5, 2 and 6 give, and each move ends within 300 ms.
