---
id: TC-1
title: Every row of the table
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a line from (0,0) to (30,40), points at its ends, parallel lines 12 apart, a circle of radius 11, and an arc of radius 8.

**When** each pick is made, with the mouse at (15,60), (60,20) and (14,22) for the line.

**Then** the line gives a horizontal 30, a vertical 40 and a length of 50; the parallel lines give 12, the circle Ø22 and the arc R8.
