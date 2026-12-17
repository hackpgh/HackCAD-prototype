---
id: TC-3
title: Fractions
verifies: [C5]
---

Framework: GoogleTest.

**Given** an inch project with a = 3, and a millimetre project.

**When** the fields 1 3/8, 1-3/8, 3/4, 2 1/2 and a - 3/8 are read in the first; 1/2 in + 2mm, -3/8 in, 1 1/2 in, 3/4" and 6/4 in the second.

**Then** the values are 1.375, 1.375, 0.75, 2.5 and 2.625; then 14.7, −9.525, 38.1, 19.05 and 1.5; 3 / 2 in, with spaces, is still refused as a plain number divided by a length.
