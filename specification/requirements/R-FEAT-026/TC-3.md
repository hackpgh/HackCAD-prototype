---
id: TC-3
title: Lip, sharp corners, errors
verifies: [C1, C2, C3, C6]
---

GoogleTest.

**Given** a 42 × 42 × 5 mm bin with 4 mm corners and its top loop; a 30 × 20 × 10 mm box with sharp corners and a 2 mm square profile round its four top edges; an open profile; a profile 5 mm wide towards the axis of a corner of 2 mm radius (the inner side of the bend).

**When** the profile is joined Upside down to the bin; run round the box; the last two are tried.

**Then** the lip is one body with the bin; the box has four mitred corners, the ring cut off 2 mm square all round; the last two give open_profile and corner_too_tight with the corner's name.
