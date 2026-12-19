---
id: R-SKT-049
title: The Dimension tool never places a size twice
status: active
version: 0.13.0
rev: 0
page: REQ.SKT
slot: reqs
order: 49
source: [F-SKT-8.C8, F-SKT-8.AC10, F-SKT-8.AC11, SRC-38]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-028, R-SKT-031]
design: [SCR-SKETCH-04.S6, SCR-SKETCH-04.S7, SCR-SKETCH-04.I7]
hash: 0e67b2d893fc
---

C1: A-UI-1 MUST, when the items picked with the Dimension tool already have a dimension of the kind the mouse position chooses (the same length, horizontal or vertical extent, distance, diameter, radius, or angle between the same two lines), show no ghost, light that dimension's label, and say in the hint bar "‹item› already has a size, ‹value›. Click to change it".
C2: A-UI-1 MUST open the value field on the existing dimension on the click of C1, and add no dimension.
C3: A-SOLV-1 MUST tell, for the dimension the ghost of R-SKT-028 C5 would place, whether the other dimensions and rules of the sketch already determine its value, without changing the sketch.
C4: A-SOLV-1 MUST answer C3 within 100 ms of the ghost's kind or picked items changing, for a sketch of 200 entities.
C5: A-UI-1 MUST draw a ghost whose value is already determined (C3) as a reference, grey with its value in brackets, and say in the hint bar "The other sizes give ‹value› already, so this one would only measure", before the click.
C6: A-UI-1 MUST place the dimension of C5 as a reference on the click, open no value field, and not open the conflict card.
C7: A-UI-1 MUST NOT open the conflict card of R-SKT-023 for a dimension placed with the Dimension tool before a value is typed into it.
V1: For a line with a length, a rectangle with its width on the top edge, a circle with a diameter and two lines with an angle, each second pick is read for its ghost, hint, and what the click adds; the conflict card never opens.
<!-- file: TC-1.md -->
---
id: TC-1
title: A size that is there is offered to change
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a sketch with a line of length 105 (driving) and a circle of diameter 30 (driving), and the Dimension tool on.

**When** the line is clicked and the mouse is moved beside it, then the click is made; then Esc, and the circle is clicked and the mouse moved, and the click is made.

**Then** no ghost shows; the 105 label is lit; the hint bar reads "Line 1 already has a size, 105. Click to change it"; the click opens the value field on the 105 label and the sketch has the same number of dimensions as before. The same for the circle with "Circle 1 already has a size, Ø30". Picking the line with the mouse above its bounding box (its horizontal extent, another kind) shows a ghost as before.
<!-- file: TC-2.md -->
---
id: TC-2
title: A size the others decide is placed as a reference
verifies: [C3, C5, C6]
---

Framework: Qt Test.

**Given** a 100 × 60 rectangle with the width 100 on its top edge and the height 60 on its left edge, both driving.

**When** the bottom edge is picked with the Dimension tool, the mouse is moved below it, and the click is made.

**Then** before the click the ghost is grey and reads "(100)" and the hint bar reads "The other sizes give 100 already, so this one would only measure"; after it a reference dimension (100) is added, no value field is open, the conflict card is not open, and every point is where it was.
<!-- file: TC-3.md -->
---
id: TC-3
title: The solver tells a determined value without changing the sketch
verifies: [C3, C4]
---

Framework: Catch2.

**Given** the fixtures of the solver tests: the rectangle of TC-2, a triangle with three sides sized, and a 200-entity sketch fully defined but for one free line length.

**When** the solver is asked whether a candidate dimension is determined: the rectangle's bottom length, the triangle's third angle, the free line's length, and the line's length with the free line's end dragged first.

**Then** the answers are yes, yes, no and no; the sketch's constraints and coordinates are bit-identical before and after each question; each answer on the 200-entity sketch takes under 100 ms.
<!-- file: TC-4.md -->
---
id: TC-4
title: The conflict card stays for typed values
verifies: [C7]
---

Framework: Qt Test.

**Given** a triangle with sides 30 and 40 sized, and the third side free.

**When** the third side is dimensioned with the tool (it is not determined, so the ghost is a normal one), and 80 is typed and Enter pressed.

**Then** the click places a driving dimension with its present value and opens the value field, without the conflict card; on Enter with 80, which the shape cannot take, the conflict card opens as R-SKT-023 says, naming the three sizes.
<!-- file: prose.md -->
**Requirement.** The Dimension tool never puts a second size on a shape (SRC-38). When the picked items already carry the size the mouse points at, the tool lights that size instead of a ghost and a click opens it for a new value. When the other sizes and rules already decide the value, the ghost is shown before the click as a reference in grey brackets, and the click places it as a reference, which only measures. Either way nothing is added that could clash, so the conflict card does not open for a size the tool places.

**Rationale.** The developer found that a shape that was already dimensioned took a second size, which then clashed. The conflict card explains a clash after the fact; it is better that the tool does not make one. A reference is still useful, to read a size that follows from the others (F-SKT-8.AC4), so the redundant case places one rather than refusing.

**What stays with the conflict card.** A typed value the shape cannot take (a triangle side longer than the other two together), a rule added to geometry that sizes already fix, Make driving on a reference (R-SKT-031 C6), and a parameter whose new value clashes. These are clashes no pick can foresee.

**Notes for the builder.** C3 asks the solver about a candidate constraint without adding it: the redundancy test that already turns a placed size into a reference (R-SKT-031 C8) can run on a copy, or on the Jacobian rank with and without the candidate. "The same kind" compares the constraint type and the entities, in either order. C4 is checked when the kind or the items change, not on every mouse move.

**Verification.** For a line with a length, a rectangle with its width on the top edge, a circle with a diameter and two lines with an angle, each second pick is read for its ghost, hint and what the click adds; the conflict card never opens.

- TC-1 (Qt Test): A size that is there is offered to change.
- TC-2 (Qt Test): A size the others decide is placed as a reference.
- TC-3 (Catch2): The solver tells a determined value without changing the sketch.
- TC-4 (Qt Test): The conflict card stays for typed values.
