---
id: TC-2
title: Copying a machine
verifies: [C2, C3, C4]
---

**Runner.** Qt Test (shell)

**Given** New machine is started as a copy of the Shapeoko.

**When** the travel step is reached.

**Then** all three travels are empty, and the air-cut test is outstanding.
