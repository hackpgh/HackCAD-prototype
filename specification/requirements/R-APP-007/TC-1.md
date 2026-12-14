---
id: TC-1
title: Copies come every minute and only when needed
verifies: [C1, C2]
---

GoogleTest, core, with a simulated clock.

**Given** a saved project whose checksum is known.
**When** one change is made at 0 s and another at 70 s, and the clock runs to 300 s.
**Then** copies are written at 60 s and 130 s and at no other time, both in the application data folder, and the project file's checksum is unchanged.
