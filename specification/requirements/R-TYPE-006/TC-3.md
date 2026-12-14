---
id: TC-3
title: Active tool and narrow bar
verifies: [C6, C7]
---

Qt Test, shell.

**Given** Extrude active on a face.
**When** the selection changes to an edge, and then the window is narrowed to 1280 px.
**Then** Extrude stays highlighted and visible, and tools that do not fit are listed under "More ▾" in the same order.
