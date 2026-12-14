---
id: TC-4
title: No overlaps
verifies: [C7, C8]
---

Framework: GoogleTest.

**Given** the handheld case sketch with twenty dimensions and four equal R12 corners, at zooms of 50, 100 and 400%.

**When** the layout is computed.

**Then** no two label boxes meet, none meets the outline, and there is one R12.
