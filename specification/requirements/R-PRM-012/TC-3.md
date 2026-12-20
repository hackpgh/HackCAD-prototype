---
id: TC-3
title: Suppressed by hand
verifies: [C6]
---

Framework: GoogleTest.

**Given** Magnet holes with the condition magnets = yes, and Magnet holes and the pattern suppressed by hand.

**When** magnets becomes no and then yes.

**Then** the holes are not built at any time, and their state says suppressed, not off.
