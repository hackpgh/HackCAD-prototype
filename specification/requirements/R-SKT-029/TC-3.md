---
id: TC-3
title: Flip moves nothing
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** the placed 105° dimension.

**When** it is flipped to 75°, and then to 255°.

**Then** the value is 75° and then 255°, and every coordinate is bit-identical throughout.
