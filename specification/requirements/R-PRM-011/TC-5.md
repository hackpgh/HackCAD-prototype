---
id: TC-5
title: Other units
verifies: [C9]
---

Framework: GoogleTest.

**Given** a project in inches with slot = 3, slip = 0.5 and half = slot / 2 + slip.

**When** slot and half are copied and pasted in a project in mm.

**Then** slot is 76.2 mm, slip comes along with 12.7 mm, and half is 50.8 mm.
