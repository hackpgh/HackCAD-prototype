---
id: TC-1
title: Two conflicts
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** a simulated board job on a Ready test profile, after which SDA is moved over 5V, and D2 to 0.05 mm from GND with a clearance of 0.2 mm.

**When** the job is simulated again and posted, and then both are fixed and it is simulated and posted.

**Then** the first is refused with both pairs of nets and their places; the second is posted.
