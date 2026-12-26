---
id: TC-3
title: Turning, mirroring and Esc
verifies: [C3, C11]
---

Framework: Qt Test.

**Given** an open sketch with a drawn point at (20, 0), and a V-slot rail, whose outline from the front is not symmetric after a turn.

**When** Add to this sketch is clicked, R is pressed once and M once, the pointer goes near the drawn point and Enter is pressed; the same is begun again and Esc pressed.

**Then** the shape lies turned by 90° and mirrored with its middle exactly on (20, 0); after Esc the sketch is as before and has no new undo step.
