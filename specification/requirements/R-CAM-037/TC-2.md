---
id: TC-2
title: Probe or by hand
verifies: [C2, C3, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** profiles with a probe and a test probe block, with a probe and no block, and without a probe.

**When** the height map is started on each.

**Then** the first gives a file with 15 points, travel at the safe height, probing no lower than -3 mm and no spindle start; the other two show the manual steps.
