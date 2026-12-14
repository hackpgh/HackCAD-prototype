---
id: TC-1
title: Mixed lengths
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a millimetre project and an inch project.

**When** 3 in + 5 mm, 25mm, 0.75", 1', 10 mil and 2 + 5 mm are typed in a length field in each.

**Then** in the first they are 81.2, 25, 19.05, 304.8, 0.254 and 7 mm; in the second the last one is 55.8 mm and the others are the same.
