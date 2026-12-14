---
id: TC-2
title: Beside a wall
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** the same face with a wall 10 mm high along one edge.

**When** the path is made.

**Then** the wall is not touched, and the strip beside it is reported with its width.
