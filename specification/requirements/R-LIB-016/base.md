---
id: R-LIB-016
title: Router bases by model, or measured by the member
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 16
requires: [R-LIB-002, R-FEAT-016]
source: [F-LIB-1.AC4, F-LIB-1.AC5, F-LIB-1.C5]
constrained_by: [A-LIB-1, A-UI-1, M-LIB-1]
design: [SCR-LIB-01.E7, DLG-LIB-03]
hash: f09001a9b00b
pins: [specification@0.21.3]
---

C1: A-LIB-1 MUST ship a Router bases shelf with bases and insert plates by maker and model, each with plate size, hole pattern, screw size, centre opening and source.
C2: A-UI-1 MUST offer the hole pattern of a listed base in the Hole tool, centred on a picked round edge or point.
C3: A-UI-1 MUST let a plate be described as round or rectangular with size, corner radius, thickness, up to 12 holes (on a bolt circle or by X and Y), hole size and centre opening, with a picture to scale that marks the measure to take next.
C4: A-LIB-1 MUST compute the bolt circle from the distance between the outer edges of two opposite holes as that distance minus the hole diameter.
C5: A-UI-1 MUST keep Save off and name the first missing measure, and mark a hole outside the plate red.
C6: A-LIB-1 MUST save the plate to My library as a part with a footprint and the source "Measured by me, <date>".
V1: A plate is measured from known numbers and compared with a listed one.
<!-- file: TC-1.md -->
---
id: TC-1
title: From the list
verifies: [C1, C2]
---

Qt Test.

**Given** a table top with a round bit opening, and a listed base with four holes on a 5 1/2 in circle.

**When** the base is chosen in the Hole tool and the opening's edge clicked.

**Then** four holes lie on a Ø139.7 mm circle (± 0.01) around the opening.
<!-- file: TC-2.md -->
---
id: TC-2
title: Measured
verifies: [C3, C4, C6]
---

Qt Test.

**Given** a round plate of 6 in with four 1/4 in holes and an edge-to-edge distance of 5 3/4 in.

**When** the values are typed and Save clicked.

**Then** the bolt circle is 5 1/2 in; the part is in My library with "Measured by me" and today's date, and cuts the same holes as the base of TC-1.
<!-- file: TC-3.md -->
---
id: TC-3
title: Incomplete and outside
verifies: [C5]
---

Qt Test.

**Given** the dialog with a 6 in plate and no hole size; then a bolt circle of 6 1/2 in.

**When** Save is looked at in each case.

**Then** at first it is off and the hole size is named; then the holes are red with "This hole is outside the plate".
<!-- file: prose.md -->
**Requirement.** The Router bases shelf lists bases and insert plates by maker and model, with their size, holes, screws, opening and source. The pattern can be used directly in the Hole tool, centred on the bit opening. If a model is missing, "Measure from my plate" asks for round or rectangular, the size, the thickness and the holes, and a picture to scale shows which measure comes next. Callipers cannot reach the centres of holes, so the distance from outer edge to outer edge of two opposite holes can be typed, and HackCAD subtracts the hole's diameter. A hole outside the plate turns red. The result is kept in My library as a normal part, marked as measured by the member.

**Rationale.** Router bases differ from model to model, and wrong holes ruin a finished table top (SRC-20#p11, SRC-15#p25).

**Verification.** A listed and a measured plate side by side.
