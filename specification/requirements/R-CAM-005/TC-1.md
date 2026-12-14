---
id: TC-1
title: Inch sizes are exact
verifies: [C1, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a tool "1/4 in flat upcut", drawer B3, 2 flutes.

**When** it is saved and reopened.

**Then** the size reads 1/4 in and the calculation uses 6.35 mm exactly.
