---
id: TC-4
title: No overlaps
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** a handheld case drawn in the test (outline, screen, four buttons, a port and two screw holes) with twenty dimensions and four equal R12 corners, at zooms of 50, 100 and 400%.

**When** the layout is computed.

**Then** no two label boxes meet, none covers the outline (touching it at the edge of its box is allowed), and there is one R12.
