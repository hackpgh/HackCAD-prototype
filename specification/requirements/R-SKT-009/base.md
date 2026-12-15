---
id: R-SKT-009
title: Draw slots, polygons and ellipses
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 9
source: [F-SKT-2.C1, F-SKT-2.AC2, F-SKT-2.AC3]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.E11]
hash: 48344ae74c95
pins: [specification@0.5.0]
---

C1: A-UI-1 MUST draw a slot from its two centres and then its width.
C2: A-DOC-1 MUST create a slot as two parallel lines and two tangent arcs with a construction centre line, and dimension its overall length and its width.
C3: A-UI-1 MUST draw a regular polygon from its centre and a corner, with 3 to 64 sides, starting at 6.
C4: A-DOC-1 MUST keep a polygon's sides equal and its corners on one construction circle.
C5: A-UI-1 MUST draw an ellipse from its centre, the end of its long axis and the end of its short axis, and accept a typed full length for each axis.
C6: A-UI-1 MUST show the reason beside the value and draw nothing when the number of sides is outside 3 to 64, or a slot's length is less than its width.
V1: Each tool's result is compared with its exact outline and its area.
<!-- file: TC-1.md -->
---
id: TC-1
title: Two bread slots
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** an empty sketch.

**When** two slots of length 30 and width 6 are made with centre lines 16 apart.

**Then** each has an area of 30 × 6 − (4 − π) × 9 = 172.27 mm² within 0.01, dimensions of 30 and 6, and a construction centre line 24 long; there are two regions.
<!-- file: TC-2.md -->
---
id: TC-2
title: A hexagon
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** the Polygon tool with 6 sides, its centre at the origin and a corner at (10,0).

**When** the polygon is made, and then a corner is dragged to (12,0).

**Then** it has six sides of 10 mm, and after the drag six sides of 12 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: The toaster window
verifies: [C5]
---

Framework: Qt Test.

**Given** the Ellipse tool.

**When** (0,40) is clicked, the long axis is dragged sideways and typed as 50, and the short axis is typed as 30.

**Then** the ellipse spans x from −25 to 25 and y from 25 to 55, and both axes are driving dimensions.
<!-- file: TC-4.md -->
---
id: TC-4
title: Values out of range
verifies: [C6]
---

Framework: Qt Test.

**Given** the Polygon tool, and then the Slot tool.

**When** 2 sides are typed; then a slot of length 5 and width 6 is typed.

**Then** the messages are "A polygon needs 3 to 64 sides" and "A slot can't be shorter than it is wide", and the sketch is empty.
<!-- file: prose.md -->
**Requirement.** A slot is drawn by clicking its two centres and then setting its width. It is two straight sides and two round ends around a centre line, and its length (overall) and width are dimensioned automatically. A polygon is drawn from its centre to a corner, with 3 to 64 sides (6 to begin with; the range and the starting number are assumed). Its sides always stay equal. An ellipse is drawn from its centre by dragging out the long axis and then the short one, and each axis can be typed as its full length.

A number of sides outside the range, or a slot shorter than it is wide, is refused with the reason beside the field.

**Rationale.** SRC-24 uses slots for bread openings, given as 30 × 6, and an ellipse for a window, given as 50 × 30. Both are full sizes, so the typed values are full sizes too.

**Verification.** Each tool's result is compared with its exact outline and its area.

- TC-1 (GoogleTest): Two bread slots.
- TC-2 (GoogleTest): A hexagon.
- TC-3 (Qt Test): The toaster window.
- TC-4 (Qt Test): Values out of range.
