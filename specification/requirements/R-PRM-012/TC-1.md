---
id: TC-1
title: Eight magnet holes
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** a 2 × 1 bin with a pattern of eight Ø6 × 2 holes, with the condition magnets = yes.

**When** magnets becomes no, and then yes.

**Then** the volume grows by 8 × π × 9 × 2 = 452.39 mm³ within 0.1 and then returns to the first value, and the holes' faces have the same names as before.
