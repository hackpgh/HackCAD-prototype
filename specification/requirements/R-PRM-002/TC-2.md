---
id: TC-2
title: Kinds
verifies: [C2, C3, C4]
---

Framework: GoogleTest.

**Given** wall = 2 mm, tilt = 15 deg.

**When** wall * 3, 100 mm / wall and 90 + tilt are evaluated; tilt is typed in a length field, and wall in a count field.

**Then** the results are 6 mm, 50 and 105°; the last two are refused with "This needs a length, but the formula gives an angle" and "This needs a plain number, but the formula gives a length".
