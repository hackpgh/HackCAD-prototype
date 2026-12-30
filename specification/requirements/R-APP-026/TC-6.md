---
id: TC-6
title: Boxes and fields can be seen
verifies: [C8]
---

Qt Test, shell.

**Given** the three themes at 100 % and 200 %, and controls that are not ticked or empty: a tick box, a radio button, a group that can be ticked, a text field, a drop-down and a number field, each on the colour of the window, of a list, of every other row and of the 3D view; rows of a list with a box, selected and not; entries of a menu with a box, one of them under the pointer.
**When** each is drawn without the focus, and the controls and rows also with the keyboard focus, and the pixels at its edge are read.
**Then** the edge has a contrast of 3:1 or more to the ground beside it, for the controls on each of the four sides.
