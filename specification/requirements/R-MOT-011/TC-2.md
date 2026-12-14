---
id: TC-2
title: Other cases
verifies: [C2, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** crank, coupler, rocker, ground of (17, 30, 18, 28), (20, 30, 18, 28), (30, 28, 25, 10), (6, 5, 5, 28) and (0, 30, 18, 28).

**When** each is checked.

**Then** they are a triple rocker whose crank does not turn fully, a change point with a warning, a double crank, "cannot meet", and a refused length.
