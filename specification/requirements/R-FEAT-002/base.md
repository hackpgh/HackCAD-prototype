---
id: R-FEAT-002
title: Extrude regions with direction, start, taper and operation
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 2
requires: [R-FEAT-001, R-HIST-004]
source: [F-FEAT-1.AC1, F-FEAT-1.AC3, F-FEAT-1.AC4, F-FEAT-1.AC8]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-PRM-1, M-FEAT-1, M-BODY-1]
design: [SCR-MODEL-05.E1, SCR-MODEL-05.E2, SCR-MODEL-05.E3, SCR-MODEL-05.E4, SCR-MODEL-05.E5, SCR-MODEL-05.E6, SCR-MODEL-05.S1, SCR-MODEL-05.S6]
hash: b7163f3a1020
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST extrude one or more closed regions of a sketch, or flat faces, in one step.
C2: A-EVAL-1 MUST support the directions One side, Symmetric (the distance is the total) and Two distances, and the end To face, which follows that face.
C3: A-EVAL-1 MUST start the extrude on the sketch plane or at an offset from it, positive in the extrude direction.
C4: A-EVAL-1 MUST taper the sides by −45° to +45°, where a positive angle makes the section smaller with distance.
C5: A-EVAL-1 MUST support New body, Join, Cut and Intersect on all bodies of the part that the shape touches, or on those the member picks.
C6: A-EVAL-1 MUST return an error when a Join, Cut or Intersect touches no body, when the taper closes the section before the end, and when To face does not meet the shape.
C7: A-EVAL-1 MUST remove zero-thickness remains and merge faces that lie in one surface after Join.
C8: A-UI-1 MUST let every number of the panel be a number with unit, an expression or =name.
V1: The tutorial extrudes are rebuilt and measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Footprint, offset and symmetric
verifies: [C1, C2, C3, C8]
---

GoogleTest.

**Given** a 90 × 60 mm rectangle with 8 mm corners and body_h = 70.

**When** it is extruded by =body_h; then with a start offset of 2 mm; then Symmetric with 70 mm.

**Then** the volume is 374,154.335 mm³ (± 0.01) each time; Z runs from 0 to 70, 2 to 72 and −35 to 35. With body_h = 80 the first reaches Z 80.
<!-- file: TC-2.md -->
---
id: TC-2
title: Taper
verifies: [C4, C6]
---

GoogleTest.

**Given** a 40 × 40 mm square.

**When** it is extruded 20 mm with a taper of 3°, and 20 mm with 45°.

**Then** the top is 37.904 mm wide and the volume 30,352.248 mm³ (± 0.01). The second is refused with code taper_closes and the value 20 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Operations
verifies: [C5, C6, C7]
---

GoogleTest.

**Given** a 40 × 40 × 10 mm block and a 20 × 10 mm region on its top, with one long side in line with the block's side.

**When** the region is extruded 5 mm up as Join, 5 mm down as Cut, through as Intersect, up as New body, and 5 mm up as Cut.

**Then** the volumes are 17,000, 15,000 and 2,000 mm³; New body gives two bodies of 16,000 and 1,000 mm³; the joined block has one merged side face; the last gives code touches_nothing.
<!-- file: TC-4.md -->
---
id: TC-4
title: To face
verifies: [C2, C6]
---

GoogleTest.

**Given** two blocks, the second with a top at Z 30, and a region at Z 0 below it.

**When** the region is extruded to that top face; the second block becomes 10 mm higher; then it is moved aside.

**Then** the extrude ends at Z 30, then at Z 40, then fails with code end_not_met.
<!-- file: TC-5.md -->
---
id: TC-5
title: The panel
verifies: [C1, C8]
---

Qt Test.

**Given** a sketch with two separate regions.

**When** E is pressed, both regions are clicked, "1/2 in + 2mm" is typed and Enter pressed in a millimetre project.

**Then** the panel says "2 regions", the distance is 14.7 mm, and one step appears in the history.
<!-- file: prose.md -->
**Requirement.** One step can extrude several closed regions or flat faces. The distance goes to one side, to both sides equally (the typed value is the total), or to each side separately; or the shape ends at a picked face and follows it. It can start at an offset from the sketch. The sides can lean by −45° to +45° (assumed limits); a positive taper leans them in. The result makes a new body, joins, cuts, or keeps the overlap, on every body it touches unless the member picks some. After a join, faces in one plane become one face. Errors are given when there is nothing to join or cut, when the taper closes the shape before its end ("the sides meet before 26 mm"), and when the end face is not met. Every field takes a number with unit, an expression or a parameter.

**Rationale.** These options are those of the reference guide (SRC-18#p23). The tutorials use the offset start (carriage), the taper (case) and New body, Join and Cut.

**Verification.** Volumes and bounding boxes against hand calculations.
