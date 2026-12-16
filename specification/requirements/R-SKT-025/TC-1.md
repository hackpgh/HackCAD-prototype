---
id: TC-1
title: Horizontal twice
verifies: [C1, C2, C3, C5]
---

Framework: Qt Test.

**Given** a horizontal line and an undo stack with three entries.

**When** Shift+H is pressed with the line selected.

**Then** the constraint count and the undo stack are unchanged, and the hint bar shows "Line 1 is horizontal already, so this rule wasn't added" for at least 4 seconds.
