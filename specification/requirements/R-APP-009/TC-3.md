---
id: TC-3
title: Status bar and hover
verifies: [C5, C6]
---

Qt Test, shell.

**Given** a woodworking project with the parameter `depth` = 25 mm, showing `31/32`.
**When** the pointer rests on the value, then "Millimetres" is chosen from the units in the status bar, and then Undo is pressed.
**Then** the tooltip reads `25 mm`; the value then reads `25`; and after Undo it reads `31/32` again.
