---
id: R-SKT-010
title: Obvious rules are added while drawing
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 10
source: [F-SKT-3.C2, F-SKT-3.AC1]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E5, SCR-SKETCH-01.I5, UXR-SKETCH-003.C1]
hash: 40d19fc23530
---

C1: A-SOLV-1 MUST propose a horizontal or vertical constraint for a new line within 3° of that direction.
C2: A-SOLV-1 MUST propose a coincident, midpoint or on curve constraint for a new point within 8 screen pixels of an existing point, the middle of a line, or a curve, in that order of preference.
C3: A-SOLV-1 MUST propose a tangent constraint for an arc drawn from the end of a line or arc and starting within 3° of its direction.
C4: A-SOLV-1 MUST propose a parallel or perpendicular constraint for a new line that meets an existing line within 3° of 0° or 90°, only when C1 proposes nothing.
C5: A-UI-1 MUST show the glyph of each proposed constraint while the shape is being drawn, and add the constraint when the shape is finished.
C6: A-UI-1 MUST add no automatic constraint to a shape drawn while Alt is held, except the joins inside the shape itself.
C7: A-SOLV-1 MUST NOT propose a constraint that is implied by, or clashes with, those already there.
V1: Lines at 2.9° and 3.1° are drawn, with and without Alt, and the rules that were added are compared.
<!-- file: TC-1.md -->
---
id: TC-1
title: Nearly level
verifies: [C1, C5]
---

Framework: Qt Test.

**Given** the Line tool.

**When** a line is drawn at 2.9° from level, 60 mm long, and then another, away from the first, at 3.1°.

**Then** the first has a horizontal rule and the glyph —, and is level; the second has no rule and keeps its angle.
<!-- file: TC-2.md -->
---
id: TC-2
title: Alt draws as is
verifies: [C6]
---

Framework: Qt Test.

**Given** the Line tool with Alt held.

**When** a line at 1° is drawn, ending 4 pixels from an existing point; then a rectangle is drawn with Alt held.

**Then** the line has no constraints and is at 1°; the rectangle's corners are joined, and it has no rule that ties it to other geometry.
<!-- file: TC-3.md -->
---
id: TC-3
title: Order of preference
verifies: [C2]
---

Framework: GoogleTest.

**Given** a line from (0,0) to (40,0) at a scale of 10 pixels per mm.

**When** new points are placed at (40.5, 0.3), (20.4, 0.2) and (10, 0.5).

**Then** the proposals are coincident with the end point, midpoint, and on curve.
<!-- file: TC-4.md -->
---
id: TC-4
title: Tangent and square
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** a line at 30°.

**When** an arc is started at its end at 31°, and a line is started on it at 119°.

**Then** the proposals are tangent and perpendicular.
<!-- file: TC-5.md -->
---
id: TC-5
title: Nothing redundant
verifies: [C7]
---

Framework: GoogleTest.

**Given** a horizontal line.

**When** a second line is drawn from its end at 1° from level, and then a third line that joins two already locked points at 1° from level.

**Then** for the second line only horizontal is proposed, not parallel as well; for the third line nothing is proposed beyond the two joins.
<!-- file: prose.md -->
**Requirement.** While a shape is drawn, HackCAD adds the rules the member most likely means:

- A line within 3° of level or upright becomes horizontal or vertical.
- A point within 8 pixels of another point joins it. Failing that, it takes the middle of a line, or lies on a curve.
- An arc that continues a line becomes tangent to it.
- A line that meets another within 3° of parallel or square takes that rule, if it is not already level or upright.

Each rule's mark shows faintly during the drawing. Holding Alt turns all this off, except for the joins that hold the new shape together. A rule that is already implied, or that would clash, is never added. The 3° and the 8 pixels are assumed values; the sources say "drawn nearly flat".

**Rationale.** Most rules in a good sketch are the obvious ones. Adding them automatically, and visibly, removes work without hiding anything.

**Verification.** Lines at 2.9° and 3.1° are drawn, with and without Alt, and the rules that were added are compared.

- TC-1 (Qt Test): Nearly level.
- TC-2 (Qt Test): Alt draws as is.
- TC-3 (GoogleTest): Order of preference.
- TC-4 (GoogleTest): Tangent and square.
- TC-5 (GoogleTest): Nothing redundant.
