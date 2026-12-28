---
id: R-MACH-001
title: Metal stock library
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 1
source: [F-MACH-1.C1, F-MACH-1.C2, F-MACH-1.AC1, F-MACH-1.AC2, F-MACH-1.AC3]
constrained_by: [A-LIB-1, A-EVAL-1, A-DOC-1, M-STOCK-1]
design: [SCR-MACH-01.E1, SCR-MACH-01.E2, SCR-MACH-01.E3, SCR-MACH-01.E4, SCR-MACH-01.S1, SCR-MACH-01.S2, SCR-MACH-01.I1, SCR-MACH-01.I2, SCR-MACH-01.A1]
requires: [R-WOOD-001, R-WOOD-002]
hash: fac1b9bcdde3
pins: [specification@0.21.3]
---

C1: A-LIB-1 MUST hold metal stock in the shapes flat bar, plate, round, square, tube (round and square) and angle, each with its section sizes, the alloys it comes in, and the source of its sizes.
C2: A-LIB-1 MUST ship at least five inch and five metric sizes for each shape, among them flat bar 1/4 × 2 in and 6 × 50 mm, and the alloys aluminium 6061-T6, steel 1018, stainless 304 and brass 360.
C3: A-EVAL-1 MUST make from a section and a length a solid with the exact section, hollow for tube, and with square corners for angle.
C4: A-EVAL-1 MUST refuse a length that is not greater than 0, and a tube whose wall is half its width or more.
C5: A-DOC-1 MUST store the stock and the alloy on the part, give it the process cnc in Machining projects, and offer stock.thickness and stock.width as for wood.
C6: A-LIB-1 MUST let a space add and override sizes in the same way as for lumber.
V1: Each shape in both unit systems gives the right section area, and stock and alloy stay on the part.
<!-- file: TC-1.md -->
---
id: TC-1
title: Sections
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** the shipped library,
**when** 10 in or 100 mm is made of flat bar 1/4 × 2 in, flat bar 6 × 50 mm, round 1 in, round tube 1 in with a 1/8 wall, and angle 1 × 1 × 1/8 in,
**then** volumes are 5 in³, 30000 mm³, 7.854, 3.436 and 2.344 in³ (± 0.1 %); every shape has at least five sizes per unit system and every size a source.
<!-- file: TC-2.md -->
---
id: TC-2
title: Refusals
verifies: [C4]
---

GoogleTest.

**Given** a square tube of 1 in,
**when** a wall of 1/2 in, or a length of 0, is asked for,
**then** both are refused, naming the wall and the length.
<!-- file: TC-3.md -->
---
id: TC-3
title: What the part remembers
verifies: [C5, C6]
---

GoogleTest.

**Given** a Machining project and a size 5 × 45 mm added by the space,
**when** a part is made from it in brass 360, saved and reopened without the library,
**then** the part has the process cnc, brass 360, `stock.thickness` = 5 mm and `stock.width` = 45 mm.
<!-- file: prose.md -->
**Requirement.** Metal stock works like lumber. There are six shapes: flat bar, plate, round, square, tube (round or square) and angle. Each has at least five inch and five metric sizes, and comes in aluminium 6061-T6, steel 1018, stainless 304 or brass 360. Pick a size, give a length, and a solid with exactly that section appears; tubes are hollow. The part remembers the stock and the alloy for its drawing and for the CNC job. `stock.thickness` and `stock.width` work as they do for wood. A space can add its own sizes. A length of zero or an impossible tube wall is refused.

**Rationale.** MC-1 asks for inch and metric sizes of these shapes (SRC-15#p20). The sources give no sizes or alloys: the lists are assumed and should be checked against what the space's supplier sells. Real angle has rounded inside corners; square ones are a simplification.

**Verification.** GoogleTest on section areas.
