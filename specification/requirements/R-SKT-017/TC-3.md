---
id: TC-3
title: Remove and undo
verifies: [C5]
---

Framework: Qt Test.

**Given** a defined rectangle.

**When** the bin of "Top edge is horizontal" is clicked, and then undo is pressed.

**Then** the row disappears and the top edge becomes free; after the undo the row is back and the edge is defined.
