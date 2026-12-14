---
id: TC-1
title: The slider
verifies: [C1, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a slide from 0 to 500 mm at 100 mm, driven by a belt, and a pan from -45 to 45 degrees at 10 degrees.

**When** Test full travel is run.

**Then** there are three parts, slide, pan and both, with every limit reached within 0.001; the motor is not run separately, and the joints end at 100 mm and 10 degrees.
