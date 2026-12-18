---
id: TC-2
title: Where it is offered
verifies: [C4]
---

Qt Test.

**Given** the mirrored motor end and a mirrored plain box.

**When** the menu of each is opened.

**Then** it is enabled on the first, and grey with "Works on a copy of a motor mount" on the second.

Test: `viewport_pattern_test` `onlyAMirroredMotorMountBecomesAnIdlerEnd`. The action is "Make this an idler end…" in the Insert menu of the Model workspace.
