---
id: TC-1
title: One corner group in two styles
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a 200 × 80 outline with the top corners at r_corner = 12 mm and the bottom ones at 8.

**When** the labels are read in Guided and in Standard.

**Then** Guided has the pill "r_corner = R12 mm" with the letter A at its arc's centre, one "= A" tag, "R8" with the letter B, and one "= B" tag; Standard has "2X R12", "2X R8" and no tags.
