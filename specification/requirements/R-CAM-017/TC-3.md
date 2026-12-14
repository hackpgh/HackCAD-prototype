---
id: TC-3
title: No room
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a blank with a 10 mm margin.

**When** a flip is added with 6.35 mm pins.

**Then** it is refused, and a margin of at least 12.35 mm is asked for.
