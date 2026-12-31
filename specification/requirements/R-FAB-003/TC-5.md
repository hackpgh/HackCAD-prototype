---
id: TC-5
title: As often as placed
verifies: [C3, C6]
---

**Runner.** GoogleTest (core) and Qt Test (shell)

**Given** laser and cut parts placed several times, and one that is not placed.

**When** the groups are listed and the laser file is made.

**Then** the groups count every placing, the file has that many outlines side by side, and the window names the part that is not placed.
