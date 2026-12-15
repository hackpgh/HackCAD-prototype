---
id: TC-9
title: Undo in the middle of a chain
verifies: [C11, C15]
---

Framework: Qt Test, `viewport_drawing_test`.

**Given** a chain of three lines that is still being drawn.

**When** Undo is chosen once and the next point is clicked.

**Then** the sketch has three lines, the last one starts at the end of the second, and three more undos empty the sketch.
