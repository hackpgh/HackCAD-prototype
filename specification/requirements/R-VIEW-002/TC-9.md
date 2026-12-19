---
id: TC-9
title: A plain drag orbits, wherever it starts
verifies: [C16, C18]
---

Qt Test, shell.

**Given** a 100 mm box in the Model workspace, nothing selected, no tool on, in SketchUp style and then in Fusion style; then the same box with a sketch open on its top face holding a line.

**When** the hint bar is read; a left drag of 50 px is made from empty space and one from a face of the box; a left press is moved 1 px and released on the face; in the open sketch a left drag is made from empty space and one from the line; a left drag is made from the view cube.

**Then** the hint bar says "Click to select · Drag to turn the view · Option + drag to move it · Shift + drag for a box" (Alt on Windows and Linux); both drags in the Model workspace orbit about the point of C4 with vertical edges still vertical, in both styles, and select nothing; the short press selects the face; in the sketch the drag from empty space orbits and the drag from the line moves the line and not the camera; the drag on the cube does what the cube does.
