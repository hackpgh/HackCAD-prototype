---
id: TC-3
title: The same field everywhere
verifies: [C1, C3]
---

Framework: Qt Test.

**Given** wall = 2 and n = 4.

**When** =wall * 2 is typed in a sketch dimension, an extrude distance, a fillet radius and a pattern spacing, and n in a pattern count.

**Then** each shows "= 4 mm" while typing and accepts it, and the count is 4.
