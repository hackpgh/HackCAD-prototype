---
id: R-FEAT-016
title: Make holes by screw or insert
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 16
requires: [R-HIST-005, R-FEAT-009]
source: [F-FEAT-5.AC1, F-FEAT-5.AC2, F-FEAT-5.AC3, F-FEAT-5.AC4, F-FEAT-5.AC5, F-FEAT-5.AC6]
constrained_by: [A-EVAL-1, A-KERN-1, A-LIB-1, A-UI-1, M-FEAT-1, M-LIB-1]
design: [SCR-MODEL-08.E1, SCR-MODEL-08.E2, SCR-MODEL-08.E3, SCR-MODEL-08.E4, SCR-MODEL-08.E5, SCR-MODEL-08.E7, SCR-MODEL-08.S1, SCR-MODEL-08.S2, SCR-MODEL-08.S3, SCR-MODEL-08.I1, SCR-MODEL-08.I2, SCR-MODEL-08.A1]
hash: ca01a64ab47f
pins: [specification@0.12.6]
---

C1: A-EVAL-1 MUST make Simple, Counterbore, Countersink, Tapped, Heat-set insert and Slot holes, at one or more positions in one step.
C2: A-LIB-1 MUST supply, for each screw and insert size, the clearance, head, tap-drill and insert dimensions with their source; the step MUST store the size's ID and not the numbers.
C3: A-EVAL-1 MUST go Through until it leaves the last material in its path, or to a depth measured to the full diameter, with a 118° drill point below it for drilled holes.
C4: A-EVAL-1 MUST sink a countersunk hole so deep that the top of the screw's head is level with the surface.
C5: A-EVAL-1 MUST place holes by X and Y from the face's origin, on sketch points, or centred on a round edge, and follow when these move.
C6: A-EVAL-1 MUST make a slot of the hole's width whose centres are the given length apart, along a line, an edge or an angle; "±" MUST mean half that length to each side.
C7: A-UI-1 MUST fill in the sizes from the chosen screw or insert and unlock them only for Custom.
C8: A-UI-1 MUST warn in amber when a blind hole breaks through the other side, and show the hole in red when it misses the part.
V1: Each type is made once in a block and compared with the table values.
<!-- file: TC-1.md -->
---
id: TC-1
title: Values by type
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an 80 × 40 × 10 mm block.

**When** single holes are made: M3 Simple Through; M5 Tapped 8 deep; M3 Heat-set insert; M3 Counterbore for a socket head.

**Then** the bores are Ø3.4, Ø4.2 and the insert's table value; the first removes 90.792 mm³ (± 0.001); the tapped hole has a 118° point below 8 mm; the counterbore takes the head completely.
<!-- file: TC-2.md -->
---
id: TC-2
title: Countersink is flush
verifies: [C4]
---

GoogleTest.

**Given** a #10 flat-head screw with its head diameter from the table.

**When** a countersunk hole is made.

**Then** the cone has the head's diameter at the surface (± 0.01 mm) and the screw's angle of 82°.
<!-- file: TC-3.md -->
---
id: TC-3
title: Positions follow
verifies: [C5]
---

GoogleTest.

**Given** a 600 × 500 mm top with a Ø38.1 hole and four holes on a Ø139.7 bolt circle centred on its edge.

**When** the large hole is moved by 20 mm in X.

**Then** the four holes move by 20 mm too and keep their angles.
<!-- file: TC-4.md -->
---
id: TC-4
title: Adjustment slot
verifies: [C6]
---

GoogleTest.

**Given** an M3 slot of ±1.5 mm along a line at 30°.

**When** it is made.

**Then** it is 3.4 mm wide, its centres are 3 mm apart, and it points at 30° (± 0.01°).
<!-- file: TC-5.md -->
---
id: TC-5
title: Change the screw
verifies: [C2, C7]
---

Qt Test.

**Given** a counterbore for M3 with locked sizes.

**When** M4 is chosen; then Custom, and 4.6 is typed for the bore.

**Then** the bore shows 4.5 and the head size of M4; with Custom the field is free and the bore becomes Ø4.6.
<!-- file: TC-6.md -->
---
id: TC-6
title: Warnings
verifies: [C8]
---

Qt Test.

**Given** a 10 mm plate and the Hole tool with a depth of 12 mm.

**When** the top is clicked, then a position beside the plate is typed.

**Then** first "Breaks through the other side" in amber and OK is possible; then the ghost is red with "This hole misses the part" and OK is off.
<!-- file: prose.md -->
**Requirement.** A hole step has a type (Simple, Counterbore, Countersink, Tapped, Heat-set insert or Slot), a screw or insert, a depth, and one or more positions. The sizes come from the library entry of the screw or insert, each with its source; the step remembers "M3 socket head", not the numbers, so changing to M4 changes every size. With Custom the member types them. A hole goes Through all material in its path or to a depth; the depth is measured where the hole has its full diameter, and a drilled hole ends in a 118° point. A countersink is just deep enough for the screw head to be level with the surface. Holes are placed by X and Y, on sketch points, or centred on a round edge, and follow these. A slot has the width of the hole, and "±1.5" lets the screw move 1.5 mm to each side.

A blind hole that breaks through gets an amber warning; a hole that misses the part is red.

The first tables hold M2 to M8, #4 to 1/4 in, #10, M2 to M5 heat-set inserts and the 1/4-20 insert. Clearance holes follow ISO 273 medium and the US normal fit; tap drills are nominal diameter minus pitch. These standards are assumed, because the sources name no table. Full thread standards come with F-MACH-3.

**Rationale.** Choosing the screw instead of looking up diameters removes a common mistake (SRC-18#p25).

**Verification.** Measures of a hole of each type.
