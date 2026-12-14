---
id: TC-1
title: Frame rate
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** the router table job on the CI reference machine at 50x.

**When** it plays for 30 s.

**Then** at least 95% of the frames take 16.7 ms or less.
