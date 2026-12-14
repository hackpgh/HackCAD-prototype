---
id: TC-3
title: Lip, sharp corners, errors
verifies: [C1, C2, C3, C6]
---

GoogleTest.

**Given** a bin's top loop; a box with sharp corners; an open profile; a profile 5 mm wide at an inner corner of 2 mm radius.

**When** the profile is joined Upside down to the bin; run round the box; the last two are tried.

**Then** the lip is one body with the bin; the box has four mitred corners; the last two give open_profile and corner_too_tight with the corner's name.
