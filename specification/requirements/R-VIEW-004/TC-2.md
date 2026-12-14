---
id: TC-2
title: Ghosts
verifies: [C4, C5]
---

Qt Test, shell.

**Given** the plate with a through hole and a 3/8 in deep slot from the top.
**When** the bottom view is opened, a sketch is started on the bottom face, and the pointer goes to the ghosted slot's corner; then the hole's edge is projected.
**Then** the slot shows as dashed lines, the pointer does not snap to it, and the projected circle's centre can be snapped to.
