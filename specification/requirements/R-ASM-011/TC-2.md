---
id: TC-2
title: Equal spacing
verifies: [C1, C9]
---

**Runner.** GoogleTest (core)

**Given** four buttons in a row with one spacing value of =gap, gap = 12.

**When** gap is changed to 14.

**Then** the distances between neighbours are 12.000, and then 14.000 mm.
