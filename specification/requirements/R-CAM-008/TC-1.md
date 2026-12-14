---
id: TC-1
title: The tutorial's countersink
verifies: [C1, C2, C5]
---

**Runner.** GoogleTest (core)

**Given** four #10 flat-head countersinks at 82 degrees, with no 82 degree countersink owned and a 90 degree V-bit owned.

**When** the operation is made.

**Then** its state is "needs a bit", and the offer reads 90 degree V-bit with 0.01 in proud, marked as the safe choice.
