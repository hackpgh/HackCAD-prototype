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

The field is the one value field of the app (R-PRM-006): "2 1/2 in", "=width/2" and a bare number in the unit of the project all arrive, and a text that is wrong keeps the field open with the reason under it.

**Verification.** Each pick in the reference guide's table gives its dimension with the right value.

- TC-1 (GoogleTest): Every row of the table.
- TC-2 (Qt Test): Angle to the axis and arc length.
- TC-3 (Qt Test): Ghost, switch and value.
- TC-4 (Qt Test): Nothing in common.
- TC-5 (GoogleTest): Sizes above zero.
- TC-6 (Qt Test): Names, formulas and units in the field.
