---
id: TC-6
title: Depths after the board changed its thickness
verifies: [C12, C13]
---

**Runner.** GoogleTest (core), Qt Test (shell)

**Given** the job of a board 1.6 mm thick with a typed depth of 1.6 mm for a hole size and for the outline.

**When** the board becomes 2.4 mm or 0.8 mm thick and the job is made again.

**Then** the holes and the outline go through the board, the outline keeps its tabs, and the panel of the job and the notes before the files name each change.
