---
id: TC-1
title: A ramp
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** an 8-bit and a 16-bit picture of 256 x 64 pixels running from black to white, and a 16-bit one of 1024 pixels, 100 mm wide and 10 mm deep.

**When** a relief is made from each.

**Then** pixel value 128 of 255 is 4.98 mm below the top within 0.01, the 8-bit steps are 0.039 mm, a 16-bit ramp of 1024 pixels has steps of less than 0.01 mm, and black high turns the slope round.
