---
id: TC-3
title: Readiness cannot be forged
verifies: [C2, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a valid profile.

**When** in turn: travel Z is 0, travel X is NaN, the highest feed is -1, spindle lowest 20000 is above highest 10000, and a file says "ready: true" with no travel.

**Then** each is Not ready and the faulty value is named.
