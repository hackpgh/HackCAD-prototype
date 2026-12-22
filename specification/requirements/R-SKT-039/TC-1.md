---
id: TC-1
title: Turned and mirrored
verifies: [C1, C2, C3, C4]
---

Framework: Qt Test.

**Given** a sketch with holes at (0,0), (31,0) and (0,10) on the top of a 100 × 100 × 10 block whose middle is (50, 50), and the first hole as anchor (the first in the list Anchor).

**When** Use here ▸ Copy, the face is clicked, R is pressed once and M once, the pointer goes near the face's middle and snaps to it, and Enter is pressed.

**Then** the new sketch on that face has holes at (0,0), (0,31) and (10,0) from the face's middle.
