---
id: TC-2
title: The Genmitsu ships not ready
verifies: [C3, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a fresh profile library.

**When** "Genmitsu (HackPGH)" is read, then given travel 300 x 180 x 45 mm, feeds and a spindle range.

**Then** it is Not ready at first, naming travel X, Y and Z, both feeds, the spindle range and the bit-change block; afterwards it is still Not ready and names only the bit-change block.
