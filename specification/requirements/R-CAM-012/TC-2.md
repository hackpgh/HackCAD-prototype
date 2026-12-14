---
id: TC-2
title: Only what changed
verifies: [C2, C5]
---

**Runner.** GoogleTest (core)

**Given** a job with five operations and a clean simulation.

**When** one pocket's depth is changed.

**Then** one operation is recalculated, and the simulation is out of date before its path is ready.
