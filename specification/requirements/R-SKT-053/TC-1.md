---
id: TC-1
title: Fields that say they take typing
verifies: [C1, C2, C3, C6]
---

Qt Test, shell.

**Given** a fresh member profile, guided mode off, an open sketch.

**When** a rectangle is begun; then a value is typed into its width and it is placed; this is repeated for two more shapes; then a fourth shape is begun; then Reset hints is pressed in Settings and a shape is begun; then guided mode is turned on after three more typed shapes.

**Then** the fields have frames and labels and the line "Type a value · Tab for the next · Enter to place" shows for the first three shapes, not for the fourth, again after Reset hints, and always in guided mode; the profile counts 3; nothing of the fields overlaps the buttons over the canvas.
