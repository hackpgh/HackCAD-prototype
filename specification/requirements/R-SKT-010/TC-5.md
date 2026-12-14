---
id: TC-5
title: Nothing redundant
verifies: [C7]
---

Framework: GoogleTest.

**Given** a horizontal line.

**When** a second line is drawn from its end at 1° from level, and then a third line that joins two already locked points at 1° from level.

**Then** for the second line only horizontal is proposed, not parallel as well; for the third line nothing is proposed beyond the two joins.
