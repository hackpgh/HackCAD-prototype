---
id: TC-2
title: Add, clear, chain, body
verifies: [C4, C5]
---

Qt Test, shell.

**Given** a box with all four vertical edges filleted.
**When** two faces are clicked with Shift, one is clicked again with Shift, empty space is clicked, a top edge is double-clicked, and then a face is double-clicked.
**Then** the selection holds 2 faces, 1 face, nothing, the 8 edges of the top outline, and then the body.
