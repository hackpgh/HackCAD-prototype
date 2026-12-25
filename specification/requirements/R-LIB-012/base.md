---
id: R-LIB-012
title: Insert the space's machines with their travel
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 12
requires: [R-LIB-004]
source: [F-LIB-2.AC6, F-LIB-2.C5]
constrained_by: [A-LIB-1, A-PROF-1, A-REND-1, M-LIB-1]
design: [SCR-LIB-02.E9, SCR-LIB-02.S4]
hash: 7aff1b1cbe3c
pins: [specification@0.20.18]
---

C1: A-LIB-1 MUST offer each machine of the space's profile that has a body, and insert it as a Reference only.
C2: A-LIB-1 MUST supply, with each machine, the box its moving parts reach, per axis from the smallest to the largest position, and the footprint of its feet.
C3: A-REND-1 MUST draw the travel box see-through with dashed edges when Travel envelope is on, which is the default for machines.
C4: A-LIB-1 MUST report which bodies of the project reach into the travel box.
C5: A-LIB-1 MUST ship the Shapeoko 3 XL as a machine body with its outside size, feet and travel, with its source stated.
V1: A stand with one post that is too high is checked against the machine.
<!-- file: TC-1.md -->
---
id: TC-1
title: Travel box
verifies: [C1, C2, C3, C5]
---

GoogleTest and off-screen renderer.

**Given** the Shapeoko 3 XL from the library.

**When** it is inserted, and Part is requested as its mode.

**Then** it is a Reference and the other mode is refused; the travel box has the place and size stated in its data (± 0.1 mm); its dashed edges are drawn, and disappear when Travel envelope is off.
<!-- file: TC-2.md -->
---
id: TC-2
title: Something in the way
verifies: [C4]
---

GoogleTest.

**Given** a stand with four posts, one of which is 50 mm too high and stands inside the travel box.

**When** the report is requested; then the post is shortened.

**Then** it names that post only, then nothing.
<!-- file: prose.md -->
**Requirement.** The machines in the space's profile can be inserted as references, for example to build a stand for one. Such a body shows the outside of the machine, its feet, and a dashed see-through box for the space in which its moving parts travel. HackCAD names the parts of the project that reach into that box. A machine can only be a reference, so it never gets into parts lists or exports. The Shapeoko 3 XL is the first one, with its source named; its measures are taken from the maker's documents when it is made.

**Rationale.** A stand that fits the machine at rest can still be hit by the gantry at the end of its travel (SRC-23#p5).

**Verification.** A stand around the machine.
