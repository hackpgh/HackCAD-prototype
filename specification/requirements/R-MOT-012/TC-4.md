---
id: TC-4
title: Too narrow
verifies: [C7]
---

**Runner.** GoogleTest (core)

**Given** a 2 mm pin with 0.3 mm running clearance and a width of 4 mm.

**When** links are made.

**Then** it is refused, and at least 4.7 mm is asked for.
