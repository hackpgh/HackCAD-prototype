---
id: R-SKT-041
title: Reference overlays line up but never join in
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 41
source: [F-SKT-10.C4, F-SKT-10.C5, F-SKT-10.AC4, F-SKT-10.AC5]
constrained_by: [A-DOC-1, A-EVAL-1, A-KERN-1, A-REND-1, A-SOLV-1, A-UI-1, A-XCH-1]
requires: [R-SKT-040, R-SKT-026]
design: [SCR-SKETCH-01, UXR-SKETCH-001.C1, UXR-SKETCH-001.C2]
hash: 4dafe4eedee7
pins: [specification@0.20.9]
---

C1: A-REND-1 MUST draw a reference overlay in violet dashes with a REF label, and use that violet for no other line.
C2: A-UI-1 MUST snap to the points, centres, edges and midpoints of a reference, and let constraints and dimensions use them.
C3: A-SOLV-1 MUST treat a reference as fixed in the sketch that shows it, and never count it as free.
C4: A-EVAL-1 MUST update the reference when its source changes, before the sketch is solved.
C5: A-KERN-1 MUST leave references out of regions.
C6: A-DOC-1 MUST place a reference where its source lies in the project, seen square to the open sketch, and let it be moved, turned in 90° steps or mirrored.
C7: A-DOC-1 MUST on Copy into sketch turn a reference, or its selected lines, into ordinary geometry and keep the constraints made to them.
C8: A-DOC-1 MUST hide, show or remove a reference on request; constraints to a hidden reference stay in force, and on removal the geometry stays where it is and becomes free.
C9: A-EVAL-1 MUST refuse a reference that would make a loop, with the reason.
C10: A-XCH-1 MUST leave references out of every export.
V1: A board sketch is lined up with a case's opening; the case is changed, and the regions and the export are checked.
<!-- file: TC-1.md -->
---
id: TC-1
title: Centre a display under the window
verifies: [C2, C3, C4]
---

Framework: GoogleTest.

**Given** a board sketch with a 40 × 30 rectangle, and the case's sketch with a 50 × 35 window centred at (12, 20), shown as a reference.

**When** the rectangle's centre is made coincident with the window's centre, and then the window moves to (15, 22).

**Then** the rectangle is centred at (12, 20) and then at (15, 22), and the reference adds no freedom.
<!-- file: TC-2.md -->
---
id: TC-2
title: Never part of it
verifies: [C1, C5, C10]
---

Framework: GoogleTest.

**Given** the same sketch, with the reference's window inside the board's outline.

**When** the regions are computed, and the sketch is exported as DXF.

**Then** there is no region for the window, the DXF holds no entity of the reference, and the reference's style is violet, dashed and labelled REF.
<!-- file: TC-3.md -->
---
id: TC-3
title: Copy into sketch
verifies: [C7]
---

Framework: GoogleTest.

**Given** the display rectangle constrained to the window.

**When** Copy into sketch is chosen for the window's top edge only, and then for the whole reference.

**Then** the first time one ordinary line is added; the second time there are four ordinary lines, the reference is gone, and the rectangle is still centred on them.
<!-- file: TC-4.md -->
---
id: TC-4
title: Hide, remove, move
verifies: [C6, C8]
---

Framework: GoogleTest.

**Given** the constrained sketch.

**When** the reference is hidden and the window moves by 3; then it is shown, turned by 90°, and finally removed.

**Then** the rectangle follows while hidden; after the turn the window is 35 × 50; after the removal the rectangle keeps its place and has a free position.
<!-- file: TC-5.md -->
---
id: TC-5
title: No loops
verifies: [C9]
---

Framework: GoogleTest.

**Given** sketch B is on a face built from sketch A.

**When** B is shown as a reference in A.

**Then** it is refused with "Sketch B is built from this sketch".
<!-- file: prose.md -->
**Requirement.** A reference shows another sketch's lines in violet dashes labelled REF. No other line uses that violet. New geometry snaps to it and can be constrained and dimensioned to it. When the other sketch changes, the reference changes and what was constrained to it follows.

A reference is never part of the sketch. It cannot be dragged by its points, closes no region and appears in no export. It comes in where the other sketch really lies, seen square to the open one, and can be moved, turned in 90° steps or mirrored.

Copy into sketch turns it, or just the selected lines, into ordinary lines. It can also be hidden, which changes nothing else, or removed, in which case the lines that depended on it stay where they are and are free again. A reference that would depend on itself is refused with the reason.

**Rationale.** SRC-16's example is a display that must sit under the case's screen window. The board must follow the case, yet the window must not be cut into the board.

**Verification.** A board sketch is lined up with a case's opening; the case is changed, and the regions and the export are checked.

- TC-1 (GoogleTest): Centre a display under the window.
- TC-2 (GoogleTest): Never part of it.
- TC-3 (GoogleTest): Copy into sketch.
- TC-4 (GoogleTest): Hide, remove, move.
- TC-5 (GoogleTest): No loops.
