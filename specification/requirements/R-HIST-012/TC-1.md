---
id: TC-1
title: Hover
verifies: [C1, C2]
---

Qt Test.

**Given** a seven-step part at the end of its history.

**When** step 2 is hovered for 600 ms, then the pointer leaves.

**Then** the preview appears after 500 ms (± 100 ms), shows step 2, and disappears; rollback position and revision are unchanged.
