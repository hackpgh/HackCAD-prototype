---
id: TC-5
title: The bit of the outline beside a pin
verifies: [C8]
---

**Runner.** GoogleTest (core)

**Given** the router table with 1/4 in pins and a 1/4 in bit for the outline.

**When** the paths are worked out, first with a margin of 1/2 in and then with one of 0.658 in and new pins.

**Then** the first outline has no path and names the pin and the margin of 0.658 in, and the second outline has a path that stays 1 mm away from both pins.
