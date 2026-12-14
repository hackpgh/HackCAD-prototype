---
id: TC-1
title: A part without a mouse
verifies: [C1, C2, C3]
---

Qt Test sending key events only.

**Given** the start screen.
**When** the script creates a 3D print project, sketches a 40 × 40 rectangle on the Top plane, extrudes it 12 mm, steps to the top face, starts a sketch on it, leaves, and saves.
**Then** the file exists with one body of 19,200 mm³; the focus visited the regions in the stated order; and at every step exactly one control had the focus ring.
