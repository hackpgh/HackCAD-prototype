---
id: TC-1
title: Rename
verifies: [C1]
---

Framework: GoogleTest.

**Given** wall = 2, inner = width - 2 * wall, a shell that uses wall, and a parameter wall_top.

**When** wall is renamed to shell_t, and then undo runs once.

**Then** the formulas read width - 2 * shell_t and shell_t, and wall_top is unchanged; after the undo they read as before.
