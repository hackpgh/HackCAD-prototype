---
id: TC-1
title: Gaps
verifies: [C1, C2, C3, C4, C8]
---

GoogleTest, core; the questions are checked with Qt Test.

**Given** four 50 mm squares, with gaps at one corner of 0.0008, 0.008 and 0.4 mm, and none.
**When** they are checked; "Join" is clicked and the question about 0.4 mm is answered "Leave it"; and export is tried without and with the confirmation.
**Then** the check reports 2 closed and 2 open with the gaps 0.008 and 0.4 mm; after Join 3 are closed; the export waits until the confirmation; and the sketch is unchanged.
