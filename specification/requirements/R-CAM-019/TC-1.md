---
id: TC-1
title: The router table as DXF
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** the two-setup job with a 9.525 mm T-track pocket.

**When** both sides are exported in mm.

**Then** two files result; A holds POCKET-9.525MM and PINS, B holds the recess mirrored about the X centre line, PINS and OUTLINE-THROUGH, and every outline is closed.
