---
id: R-SKT-031
title: Driving and reference dimensions
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 31
source: [F-SKT-8.C7, F-SKT-8.AC4]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-024, R-SKT-025, R-SKT-028]
design: [SCR-SKETCH-04.S1, SCR-SKETCH-04.S2, SCR-SKETCH-04.S3, SCR-SKETCH-04.S4, SCR-SKETCH-04.E7]
hash: 36cd27896d75
pins: [specification@0.10.1]
---

C1: A-SOLV-1 MUST enforce a driving dimension, and only measure a reference dimension.
C2: A-SOLV-1 MUST update every reference dimension after each solve.
C3: A-UI-1 MUST show a driving number in ink, a value from one parameter in purple as name = value, a formula in purple with its value, a reference in grey brackets, and a conflict in red with a warning triangle.
C4: A-UI-1 MUST open the value field when a driving dimension is double-clicked, and show "This size is measured, so it can't be typed" when a reference is.
C5: A-UI-1 MUST offer Make reference on a driving dimension and Make driving on a reference; a reference made driving keeps its measured value.
C6: A-SOLV-1 MUST handle a reference that is made driving as a new constraint, so that a clash opens the conflict card.
C7: A-UI-1 MUST show the live value of each dimension that changes while geometry is dragged.
V1: One sketch with all five states is read for its colours, its text and what each state enforces.
<!-- file: TC-1.md -->
---
id: TC-1
title: The control pod's side
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** in inches, a profile 6 deep and 1 1/2 high in front, with a sloping top at face_angle = 30.

**When** the rear height is dimensioned; then the depth becomes 7.

**Then** the rear height is grey "(4.96)" and then "(5.54)", and the angle reads "face_angle = 30°" in purple.
<!-- file: TC-2.md -->
---
id: TC-2
title: All five looks
verifies: [C3]
---

Framework: Qt Test.

**Given** one sketch with a typed 40, the parameter height = 105, the formula width / 2, a reference and a clash.

**When** the labels are read.

**Then** their styles are ink, purple, purple, grey in brackets and red with a triangle.
<!-- file: TC-3.md -->
---
id: TC-3
title: Editing in place
verifies: [C4, C7]
---

Framework: Qt Test.

**Given** a driving 40 and a reference.

**When** the first is double-clicked and 45 is typed; the second is double-clicked; a free corner is dragged.

**Then** the line is 45; the hint bar shows "This size is measured, so it can't be typed"; during the drag the labels' text changes at each step.
<!-- file: TC-4.md -->
---
id: TC-4
title: Change the kind
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** a defined sketch with a reference that reads (60).

**When** Make driving is chosen; in a second copy, one half's dimension is removed first.

**Then** in the first the result is a redundant size that stays a reference; in the second the dimension drives at 60.
<!-- file: prose.md -->
**Requirement.** A dimension either drives the sketch or only measures it. A driving one is black and can be edited with a double-click. One from a parameter is purple and shows the name and the number, such as height = 105. One from a formula is purple with its result. A reference is grey and in brackets, such as (4.96); it follows the geometry and cannot be typed. A dimension in a clash is red with a warning triangle.

The right-click menu turns one kind into the other. A reference made driving keeps its present number; if that cannot hold together with the other rules, the conflict card opens. While something is dragged, the values that change are shown live.

**Rationale.** SRC-23 step 7 shows why references matter: the member sets the slope, and the rear height (4.96) is what follows from it.

**Verification.** One sketch with all five states is read for its colours, its text and what each state enforces.

- TC-1 (Qt Test): The control pod's side.
- TC-2 (Qt Test): All five looks.
- TC-3 (Qt Test): Editing in place.
- TC-4 (GoogleTest): Change the kind.
