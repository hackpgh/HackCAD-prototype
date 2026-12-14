---
id: TC-2
title: Back to latest
verifies: [C3, C6]
---

Qt Test.

**Given** step 4, Shell 1 with a 2 mm wall, is open.

**When** the wall is set to 2.5 and then 3 mm, and Back to latest is clicked; undo is pressed once.

**Then** the part is at the end of its history with a 3 mm wall and no banner; undo gives 2 mm.
