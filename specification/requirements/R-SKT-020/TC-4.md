---
id: TC-4
title: Arrows are not in the way
verifies: [C5]
---

Framework: Qt Test.

**Given** the floating rectangle at 100% and 400% zoom.

**When** the arrow's length on screen is measured, and the mouse is pressed on an arrow that lies over the top edge and dragged.

**Then** the length is the same at both zooms, and the rectangle moves.
