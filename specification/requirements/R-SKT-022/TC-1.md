---
id: TC-1
title: Defined in one step
verifies: [C2, C5, C6]
---

Framework: GoogleTest.

**Given** a 240 × 105 rectangle with both sizes set and its lower left corner at (12, 7).

**When** Lock position is applied, and then one undo.

**Then** the state is `defined`, the corner is still at (12, 7), and the list has one new row; after the undo, 2 degrees of freedom are free again.
