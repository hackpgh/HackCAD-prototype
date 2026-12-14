---
id: TC-2
title: Purple labels
verifies: [C1, C6]
---

Framework: Qt Test.

**Given** fields with =wall, =wall * 2 and 5.

**When** the fields are read at rest, in the light and the dark theme.

**Then** they show "wall = 2 mm", "wall * 2 = 4 mm" in purple and 5 in ink; the contrast is at least 4.5; the first is announced as "from parameter wall".
