---
id: TC-1
title: Turned and mirrored
verifies: [C1, C2, C3, C4]
---

Framework: Qt Test.

**Given** a sketch with holes at (0,0), (31,0) and (0,10), a 100 × 100 face with its origin at its centre, and the first hole as anchor.

**When** Use here ▸ Copy, the face is clicked, R is pressed once and M once, the pointer goes to the face's centre, and Enter is pressed.

**Then** the new sketch on that face has holes at (0,0), (0,31) and (10,0).
