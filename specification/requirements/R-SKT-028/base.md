---
id: R-SKT-028
title: One Dimension tool picks the kind from the clicks
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 28
source: [F-SKT-8.C1]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-019, R-PRM-006]
design: [SCR-SKETCH-04.E1, SCR-SKETCH-04.E3, SCR-SKETCH-04.S5, SCR-SKETCH-04.I1, SCR-SKETCH-04.I2]
hash: 7081699c09ef
pins: [specification@0.10.1]
---

C1: A-SOLV-1 MUST choose the dimension from the picked items and the mouse position: a line gives its length, or its horizontal or vertical extent when the mouse is above or below, or left or right, of its bounding box; 2 points give their horizontal, vertical or direct distance by the same rule.
C2: A-SOLV-1 MUST give the shortest distance for a point and a line or for 2 parallel lines, the diameter for a circle, the radius for an arc, and the angle for 2 lines that are not parallel.
C3: A-UI-1 MUST give the angle to the horizontal when A is pressed after one line, and the arc length when L is pressed after an arc.
C4: A-UI-1 MUST switch between radius and diameter on a right-click while placing, and on the label's menu later.
C5: A-UI-1 MUST show the dimension that a click would place, with its present value, as a ghost.
C6: A-UI-1 MUST open the value field on the placed dimension, and make it driving with the typed value on Enter, or with its present value when nothing is typed.
C7: A-UI-1 MUST say in the hint bar what to pick when the items have no dimension in common, and place nothing.
C8: A-SOLV-1 MUST refuse a length, distance, diameter or radius that is zero or negative, with "This size must be more than 0".
V1: Each pick in the reference guide's table gives its dimension with the right value.
<!-- file: TC-1.md -->
---
id: TC-1
title: Every row of the table
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a line from (0,0) to (30,40), points at its ends, parallel lines 12 apart, a circle of radius 11, and an arc of radius 8.

**When** each pick is made, with the mouse at (15,60), (60,20) and (14,22) for the line.

**Then** the line gives a horizontal 30, a vertical 40 and a length of 50; the parallel lines give 12, the circle Ø22 and the arc R8.
<!-- file: TC-2.md -->
---
id: TC-2
title: Angle to the axis and arc length
verifies: [C3]
---

Framework: Qt Test.

**Given** a line at 15° to the horizontal, and an arc of radius 10 over 90°.

**When** D, the line, A and a click; then D, the arc, L and a click.

**Then** the dimensions are 15° and 15.71 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Ghost, switch and value
verifies: [C4, C5, C6]
---

Framework: Qt Test.

**Given** a circle of radius 11 with D pressed.

**When** the circle is clicked, right-clicked while placing, clicked to place, and 12 and Enter are typed; a second circle of radius 5 is dimensioned with Enter only.

**Then** the ghost reads Ø22 and then R11; the first circle has a radius of 12; the second has a driving Ø10.
<!-- file: TC-4.md -->
---
id: TC-4
title: Nothing in common
verifies: [C7]
---

Framework: Qt Test.

**Given** a closed rectangle, with D pressed.

**When** the shaded region inside it is clicked.

**Then** no dimension exists, and the hint bar reads "Click a line, a circle, or two points".
<!-- file: TC-5.md -->
---
id: TC-5
title: Sizes above zero
verifies: [C8]
---

Framework: GoogleTest.

**Given** a line of length 50 with a driving length.

**When** the value is set to 0, and then to −5.

**Then** both are refused with "This size must be more than 0", and the length is 50.
<!-- file: prose.md -->
**Requirement.** There is one Dimension tool (D). HackCAD works out the kind from what is clicked and where the mouse goes:

| Click | Result |
|---|---|
| A line | its length; with the mouse above or below, the horizontal extent; left or right, the vertical extent |
| 2 points | the direct, horizontal or vertical distance, by the same rule |
| A point and a line, or 2 parallel lines | the shortest distance |
| A circle | its diameter (Ø) |
| An arc | its radius (R) |
| 2 lines that are not parallel | the angle |
| A line, then A | the angle to the horizontal |
| An arc, then L | the length along the arc |

For a slanted line, "above or below" means outside the line's bounding box; inside it, the true length is given. A right-click switches R and Ø. A ghost shows what would be placed and its present value. After the click the value can be typed; Enter alone keeps the present value. Offsets and patterns bring their own dimensions (R-SKT-013, R-SKT-014). Sizes must be more than 0. If the two items have no dimension in common, the hint bar says what to click instead.

**Rationale.** The table follows SRC-18. One tool means that the member does not have to know the name of a dimension to place it.

**Verification.** Each pick in the reference guide's table gives its dimension with the right value.

- TC-1 (GoogleTest): Every row of the table.
- TC-2 (Qt Test): Angle to the axis and arc length.
- TC-3 (Qt Test): Ghost, switch and value.
- TC-4 (Qt Test): Nothing in common.
- TC-5 (GoogleTest): Sizes above zero.
