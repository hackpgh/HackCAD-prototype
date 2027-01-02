---
id: TC-5
title: Without the file
verifies: [C11]
---

**Runner.** GoogleTest (core)

**Given** a relief from a 16-bit picture of 300 x 120 pixels.

**When** the project is saved, opened again without the picture, and the depth is halved.

**Then** the volume is the same after opening, the new depth is made, and the samples that the project gives back are those of the picture.
