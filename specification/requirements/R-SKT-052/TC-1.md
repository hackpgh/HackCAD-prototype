---
id: TC-1
title: A hexagon becomes an octagon
verifies: [C1, C2, C3, C4, C8]
---

Qt Test, shell and core.

**Given** a sketch with a hexagon of width 40 mm centred at (10, 5), first corner at 0°, drawn with the Polygon tool; the project saved and opened again.

**When** one side of the hexagon is selected with no tool on; 8 is typed into Sides and Enter pressed; then + is clicked; then Down is pressed in the field; then undo is pressed three times.

**Then** the right panel shows "Name", then "Polygon" with Sides 6 and Width 40, then "Constraints"; after Enter the polygon has 8 equal sides, its centre at (10, 5) within 1e-6 mm, every corner on a 40 mm circle and the first at 0°; + makes 9 sides and Down 8; each change is one undo step, and three undos give the hexagon back.
