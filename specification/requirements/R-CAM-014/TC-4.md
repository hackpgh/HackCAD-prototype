---
id: TC-4
title: Too fine for the tip
verifies: [C8]
---

**Runner.** GoogleTest (core)

**Given** an engraved line 0.1 mm wide and a bit with a 0.2 mm tip.

**When** the path is made.

**Then** it is reported as 0.2 mm instead of 0.1 mm.
