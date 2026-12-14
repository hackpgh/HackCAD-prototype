---
id: TC-1
title: One corner group in two styles
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a 240 × 105 outline with the top corners at r_corner = 12 and the bottom ones at 30.

**When** the labels are read in Guided and in Standard.

**Then** Guided has the pill "r_corner = R12" with the letter A, one "= A" tag, "R30" with the letter B, and one "= B" tag; Standard has "2X R12", "2X R30" and no tags.
