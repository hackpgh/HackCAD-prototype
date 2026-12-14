---
id: TC-1
title: Apart and back
verifies: [C1, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the handheld's nine bodies.

**When** the slider is moved to 100% and back to 0.

**Then** at 100% no two boxes overlap, and at 0 all positions are exactly as before, with the document unchanged.
