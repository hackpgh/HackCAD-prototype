---
id: TC-2
title: Only the height is free
verifies: [C1, C2, C4]
---

Framework: Qt Test.

**Given** a rectangle with its lower left corner locked and its width set, selected.

**When** the arrows are read; then a height of 30 is typed.

**Then** there is one up-down arrow, on the top edge; afterwards there is none.
