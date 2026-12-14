---
id: TC-3
title: Old outline and last good solid
verifies: [C5, C6]
---

Qt Test.

**Given** a 90 × 60 sketch with sharp corners, Extrude 1 of 70 mm and Shell 1 of 2 mm; the sketch is open.

**When** the width is typed as 120, then the depth as 3 mm so that the shell fails; the last value is undone and Finish sketch is clicked.

**Then** after the first value the old 90 mm outline is dashed; after the second the 120 mm solid is still visible and the Shell 1 chip is red; after finishing no dashed line is left.
