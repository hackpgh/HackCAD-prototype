---
id: R-SKT-032
title: Dimensions are laid out like a technical drawing
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 32
source: [F-SKT-8.C4, F-SKT-8.AC5]
constrained_by: [A-DOC-1, A-REND-1]
requires: [R-SKT-028]
design: [SCR-SKETCH-04.E4]
hash: afcd8c64b0ce
pins: [specification@0.10.27]
---

C1: A-REND-1 MUST place linear dimensions outside the shape's outline, with extension lines that start 3 px clear of the geometry and end 6 px past the dimension line.
C2: A-REND-1 MUST draw an arrow at each end of a dimension line, and move the arrows outside, pointing in, when the space between the extension lines is less than 40 px.
C3: A-REND-1 MUST stack parallel dimensions on one side outwards in tiers, the shortest nearest to the shape, with the first tier 28 px out and the next ones 22 px apart.
C4: A-REND-1 MUST write all text horizontally, breaking the dimension line, or beside the line for a vertical dimension.
C5: A-REND-1 MUST draw a radius with a centre mark, thin dashed axis lines to the arc's tangent points, and a leader from the centre through the arc to a label outside.
C6: A-REND-1 MUST draw a diameter as a leader through the centre to a label outside, and an angle as an arc with an arrow at each end and its label in the angle, clear of the lines.
C7: A-REND-1 MUST NOT let a label cover the shape's outline or another label.
C8: A-REND-1 MUST dimension a group of equal features once.
C9: A-REND-1 MUST draw dimension lines 1 px wide in slate, thinner than the sketch's own lines, and 12 px text on a halo.
C10: A-DOC-1 MUST keep a label where the member has dragged it, relative to its dimension.
V1: A layout of twenty dimensions is checked for overlaps, tier distances and the position of every extension line.
<!-- file: TC-1.md -->
---
id: TC-1
title: Tiers and extension lines
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** a 240 × 105 outline at 2 px per mm, with widths of 60, 120 and 240 below it and one gap of 10 mm.

**When** the layout is computed.

**Then** the dimension lines are 28, 50 and 72 px from the outline in that order, each extension line starts 3 px from its point and ends 6 px past its line, and the 10 mm gap has its arrows outside.
<!-- file: TC-2.md -->
---
id: TC-2
title: Text direction
verifies: [C4]
---

Framework: GoogleTest.

**Given** one horizontal, one vertical and one aligned dimension at 30°.

**When** the layout is computed.

**Then** all three texts have an angle of 0; the first breaks its line and the second stands beside it.
<!-- file: TC-3.md -->
---
id: TC-3
title: Radius, diameter and angle
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** a rounded corner R12, a Ø22 hole and a 105° corner.

**When** the layout is computed.

**Then** the radius has a centre mark, two dashed lines that end at the two tangent points, and a label outside the outline; the diameter's leader passes through the centre; the angle's label box lies in the corner and crosses neither line.
<!-- file: TC-4.md -->
---
id: TC-4
title: No overlaps
verifies: [C7, C8]
---

Framework: GoogleTest.

**Given** the handheld case sketch with twenty dimensions and four equal R12 corners, at zooms of 50, 100 and 400%.

**When** the layout is computed.

**Then** no two label boxes meet, none meets the outline, and there is one R12.
<!-- file: TC-5.md -->
---
id: TC-5
title: Quiet lines, and a moved label
verifies: [C9, C10]
---

Framework: Qt Test.

**Given** one width dimension.

**When** its label is dragged 20 px outwards, and the project is saved and reopened.

**Then** the line is 1 px wide in the slate colour and the text 12 px with a halo; the label is still 20 px further out after reopening.
<!-- file: prose.md -->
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
