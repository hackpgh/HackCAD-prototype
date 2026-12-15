---
id: R-SKT-013
title: Offset, trim and extend
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 13
source: [F-SKT-2.C2, F-SKT-2.AC5]
constrained_by: [A-DOC-1, A-KERN-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-008, R-SKT-011]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.I3, SCR-SKETCH-01.I8]
hash: 89a5131ad441
pins: [specification@0.5.0]
---

C1: A-SOLV-1 MUST create curves parallel to a selected chain at a typed distance, outward when the distance is positive and inward when it is negative.
C2: A-SOLV-1 MUST keep an offset chain at its distance from its original when either changes, and show the distance as one Offset dimension.
C3: A-SOLV-1 MUST accept projected geometry as the original of an offset.
C4: A-KERN-1 MUST drop an offset segment that shrinks to nothing, and refuse an inward offset that leaves no outline, naming the largest distance that works.
C5: A-UI-1 MUST remove the piece of a curve under the pointer, up to the nearest crossing on each side, while T is held and the mouse drags, or while the Trim tool is active.
C6: A-UI-1 MUST extend a curve to the next curve it would meet when Shift is held during Trim.
C7: A-DOC-1 MUST keep the constraints of a trimmed curve that can still hold, remove the others, and report how many were removed in the hint bar.
V1: Offsets are compared with exact parallel outlines, and trimmed sketches with the expected entities and rules.
<!-- file: TC-1.md -->
---
id: TC-1
title: A 6 mm rim inside a plate
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a 200 × 190 rectangle with 30 mm top corners and 10 mm bottom corners.

**When** it is offset by −6, and then the plate's width changes to 220.

**Then** the inner outline is 188 × 178 with radii 24 and 4, and afterwards 208 × 178; there is one Offset dimension of 6 inward.
<!-- file: TC-2.md -->
---
id: TC-2
title: A case around a board
verifies: [C3]
---

Framework: GoogleTest.

**Given** a projected board outline of 220 × 85 with 2 mm corners.

**When** it is offset by 10, and then the source board becomes 230 wide.

**Then** the outline is 240 × 105 with 12 mm corners, and then 250 × 105.
<!-- file: TC-3.md -->
---
id: TC-3
title: Too far inward
verifies: [C4]
---

Framework: GoogleTest.

**Given** a 40 × 20 rectangle with one 3 × 3 notch.

**When** it is offset by −2, and then by −10.

**Then** the first gives a closed outline; the second is refused with a largest distance below 10 that itself works when tried.
<!-- file: TC-4.md -->
---
id: TC-4
title: Trim and extend
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** two lines crossing at (10,0), one from (0,0) to (30,0) and one from (10,−20) to (10,20), and a vertical line at x = 50.

**When** T is held and the mouse drags across (20,0); then, with Shift held as well, the remaining horizontal line is clicked near its right end.

**Then** the horizontal line ends at (10,0), and afterwards at (50,0).
<!-- file: TC-5.md -->
---
id: TC-5
title: Rules after a trim
verifies: [C7]
---

Framework: Qt Test.

**Given** a horizontal line with an equal rule to another line and a midpoint rule.

**When** its right half is trimmed.

**Then** it is still horizontal, the equal and midpoint rules are gone, and the hint bar reads "2 rules no longer applied and were removed".
<!-- file: prose.md -->
**Requirement.** Offset makes a parallel copy of selected curves at a typed distance: positive goes outward, negative inward. The copy stays linked by one Offset dimension, so it keeps its distance when the original changes. This also works on an outline projected from another part, such as a case drawn 10 mm around a board. Inward, short segments disappear as they shrink to nothing. An offset that would leave nothing is refused with the largest distance that works.

Trim removes the pieces of curves that the pointer passes over, each up to the nearest crossings, while T is held or the tool is on. With Shift it extends a curve to the next one instead. Rules that no longer make sense are removed, and the hint bar says how many.

**Rationale.** Offsets build rims, walls and clearances in SRC-19 and SRC-22, and they are only useful if they stay linked. Saying how many rules a trim removed keeps the promise that nothing changes silently.

**Verification.** Offsets are compared with exact parallel outlines, and trimmed sketches with the expected entities and rules.

- TC-1 (GoogleTest): A 6 mm rim inside a plate.
- TC-2 (GoogleTest): A case around a board.
- TC-3 (GoogleTest): Too far inward.
- TC-4 (Qt Test): Trim and extend.
- TC-5 (Qt Test): Rules after a trim.
