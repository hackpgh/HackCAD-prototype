---
id: TC-3
title: The model changes
verifies: [C7]
---

Qt Test, shell.

**Given** the top and bottom faces of a 10 mm high box measured, with the panel open.
**When** the height is changed to 12 mm, then an edge made by a fillet is measured and the fillet is deleted.
**Then** the value becomes 12 mm; after the deletion the pick is cleared and the panel says "The picked edge is gone".
