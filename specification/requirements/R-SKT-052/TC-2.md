---
id: TC-2
title: Rules on removed sides, and counts refused
verifies: [C5, C6, C7]
---

Qt Test, shell and core.

**Given** an octagon drawn with its centre on the origin, which holds it there, with a horizontal rule on its first side and a length of 15 mm on its seventh side.

**When** its Sides is set to 6; then to 2, to 65 and to 5.5; then empty space is clicked.

**Then** the centre rule and the rule on the first side stay, the rule on the seventh side is gone, and "1 rule on the removed sides was removed" stands under the fields; 2, 65 and 5.5 each show "A polygon has 3 to 64 sides" and leave the hexagon unchanged; the click hides the section and its line.
