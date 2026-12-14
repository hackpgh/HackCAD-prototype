**Requirement.** Dimensions look as they do on a drawing, in thin slate lines that are quieter than the sketch.

- **Widths, heights and lengths** stand outside the shape. Extension lines start just clear of it and run a little past the dimension line, which has an arrow at each end. Further dimensions step outwards, the shortest nearest to the shape.
- **A radius** has a small centre mark, dashed lines to where the arc meets the straight edges, and a leader through the arc to a label outside.
- **A diameter** has a leader through the centre to a label outside.
- **An angle** is an arc with arrows, and its label stands in the angle.

Text is always horizontal. No label covers the shape or another label. Equal corners or holes are dimensioned once. A label dragged elsewhere stays there.

The exact distances are assumed, at 100% scale: 3 px clear, 6 px past, the first line 28 px out, the next ones 22 px apart, and arrows outside below 40 px. The 12 px text on a halo is from SRC-16.

**Rationale.** The rules come from SRC-15's "Dimension display" and SRC-18's table. A sketch that reads like a drawing teaches members to read drawings.

**Verification.** A layout of twenty dimensions is checked for overlaps, tier distances and the position of every extension line.

- TC-1 (GoogleTest): Tiers and extension lines.
- TC-2 (GoogleTest): Text direction.
- TC-3 (GoogleTest): Radius, diameter and angle.
- TC-4 (GoogleTest): No overlaps.
- TC-5 (Qt Test): Quiet lines, and a moved label.
