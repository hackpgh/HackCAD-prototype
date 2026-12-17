---
id: R-SKT-036
title: A corner that is too large names the largest that fits
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 36
source: [F-SKT-7.C5, F-SKT-7.AC4]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-034]
design: [SCR-SKETCH-03.S3, SCR-SKETCH-03.I4]
hash: 04ecbdf6d464
pins: [specification@0.10.28]
---

C1: A-SOLV-1 MUST refuse a group value for which the two corners of any side together take up more than the side's length; a round of radius r at a corner of inside angle θ takes r / tan(θ/2), and a chamfer takes its distance.
C2: A-SOLV-1 MUST compute the largest value of the group that fits every side while the other groups keep theirs, rounded down to the project's display precision.
C3: A-UI-1 MUST mark the corners and the side in red and show "Largest that fits: " with the value as a button.
C4: A-DOC-1 MUST keep the former value in force until a fitting one is given.
C5: A-DOC-1 MUST, when a later change of size makes an accepted value too large, keep the change and mark the group as an error with the largest fitting value.
V1: For each fixture shape the proposed value is accepted, and a value one display step larger is refused.
<!-- file: TC-1.md -->
---
id: TC-1
title: 60 on a side of 105
verifies: [C1, C2, C3, C4]
---

Framework: Qt Test.

**Given** a 240 × 105 rectangle with all corners at 12.

**When** 60 is typed; then "Largest that fits" is clicked.

**Then** the field, the corners and the two 105 sides are red, the button reads "Largest that fits: 52.5" and the radii are still 12; after the click they are 52.5 and nothing is red.
<!-- file: TC-2.md -->
---
id: TC-2
title: Another group on the same side
verifies: [C2]
---

Framework: GoogleTest.

**Given** the same rectangle with the bottom corners at 30.

**When** 80 is requested for the top corners.

**Then** it is refused with 75.
<!-- file: TC-3.md -->
---
id: TC-3
title: Corners that are not square
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** an equilateral triangle with sides of 60.

**When** a radius of 18 is requested for all corners, and then the proposed value.

**Then** the first is refused with 17.32 in a project that shows two decimals, and 17.32 is accepted.
<!-- file: TC-4.md -->
---
id: TC-4
title: The shape shrinks later
verifies: [C5]
---

Framework: GoogleTest.

**Given** the rectangle with all corners at 50.

**When** the height becomes 80.

**Then** the height is 80, and the group has the error "Largest that fits: 40".
<!-- file: prose.md -->
**Requirement.** Two corners on one side cannot take up more than the side's length. When a value is too large, the corners and the side turn red and the card offers the largest value that fits, for example "Largest that fits: 52.5" for two equal corners on a 105 mm side. Clicking it fills it in. The former value stays in force until then.

A round of radius r takes r / tan(θ/2) off each side of a corner with the inside angle θ, which is simply r at a square corner; a chamfer takes its distance. The largest value allows for this and for the values of the other groups, and is rounded down so that it always fits. If a later change makes the shape smaller than its corners allow, the change is kept and the corner group is marked instead.

**Rationale.** The example of 60 mm corners on a 105 mm side is SRC-18's. A number that works is more useful than "invalid radius". Keeping the later change follows SRC-15: an edit is never blocked by what depends on it.

**Verification.** For each fixture shape the proposed value is accepted, and a value one display step larger is refused.

- TC-1 (Qt Test): 60 on a side of 105.
- TC-2 (GoogleTest): Another group on the same side.
- TC-3 (GoogleTest): Corners that are not square.
- TC-4 (GoogleTest): The shape shrinks later.
