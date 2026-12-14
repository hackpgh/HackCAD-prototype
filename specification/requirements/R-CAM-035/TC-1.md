---
id: TC-1
title: Width of the cut
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a 30 degree bit with a 0.1 mm tip at 0.1 mm depth.

**When** one and three passes with 50% overlap are made.

**Then** they clear 0.154 mm and 0.307 mm, each within 0.001.
