---
id: TC-3
title: Editing in place
verifies: [C4, C7]
---

Framework: Qt Test.

**Given** a driving 40 and a reference.

**When** the first is double-clicked and 45 is typed; the second is double-clicked; a free corner is dragged.

**Then** the line is 45; the hint bar shows "This size is measured, so it can't be typed"; during the drag the labels' text changes at each step.
