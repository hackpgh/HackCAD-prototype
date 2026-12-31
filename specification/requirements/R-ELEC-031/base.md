---
id: R-ELEC-031
title: Wiring list with lengths
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 31
source: [F-ELEC-6.C1, F-ELEC-6.C3, F-ELEC-6.AC2, SRC-22#p18, SRC-23#p12, SRC-24#p21, SRC-27#p20]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-ASM-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-06.E1, SCR-ELEC-06.E4, SCR-ELEC-06.E5, SCR-ELEC-06.E7, SCR-ELEC-06.S1, SCR-ELEC-06.I1, SCR-ELEC-06.I2, SCR-ELEC-06.I3, SCR-ELEC-06.I4, SCR-ELEC-06.A1]
hash: 0b46309b23bb
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST list every connection between two separate parts of the model that is not made on a board or proto board, with both pins, the net and the length.
C2: A-ELEC-1 MUST add a row and its connection in the netlist when a member picks two pins, and remove both when the row is deleted.
C3: A-ELEC-1 MUST measure a wire along its route: from pin to pin along the faces of the body between them when they share one, or otherwise straight, plus 20 mm at each end.
C4: A-ELEC-1 MUST take the longest distance over the full travel when a joint moves one end.
C5: A-ELEC-1 MUST let a typed length replace the measured one, marked as typed, until the member clears it.
C6: A-ASM-1 MUST list wires in the BOM by net colour with each length raised by 10% and rounded up to the next 10 mm.
C7: A-REND-1 MUST draw the wires as thin lines in their net's colour that can be hidden and are never exported or checked for collisions.
V1: A wire measured at 420 mm is listed as 420 mm and stands in the BOM as 470 mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: Lengths
verifies: [C3, C4, C5, C6]
---

GoogleTest.
Given two pins 380 mm apart on a straight line with no shared body, then the length is 420 mm and the BOM line is 470 mm.
Given one pin on a slide with 500 mm of travel whose distance to the other pin runs from 100 to 600 mm, then the length is 640 mm.
When 700 is typed, then the list shows 700 mm marked as typed and the BOM 770 mm; cleared, it shows 640 mm again.
<!-- file: TC-2.md -->
---
id: TC-2
title: Rows and the netlist
verifies: [C1, C2]
---

GoogleTest.
Given an ESP32 and a relay module, when pin GPIO 5 and pin IN are picked, then there is one row and the netlist has one more connection; a deleted row takes both away.
Given a connection that is made by a trace on a board, then it is not in the wiring list.
<!-- file: TC-3.md -->
---
id: TC-3
title: Wire the toaster (S8 step 20)
verifies: [C7]
---

Qt Test.
Given the toaster with ESP32-C3, LED strip, DRV8833 and motor, when its seven connections are clicked, then the panel lists 7 rows with lengths, 7 thin lines are drawn, hiding wires removes the lines, and an STL export has no wire in it.
<!-- file: prose.md -->
**Requirement.** The wiring list shows every connection that is a loose wire between modules, motors and switches: from which pin to which pin, on which net, and how long. Picking two pins adds a row and the connection; deleting the row removes both.

The length follows the route: along the faces of the body that both pins share, or straight, with 20 mm extra at each end for the connection. If one end moves, the longest distance over the whole travel counts. A member can type a length instead. The parts list adds 10% spare and rounds up to the next 10 mm: 420 mm is listed as 470 mm to cut.

In the model the wires are thin lines in the colour of their net. They can be hidden, and they are not exported.

**Rationale.** One list means the firmware and the hardware agree (SRC-23#p12). The 10% spare is the tutorial's (SRC-27#p20). The routing rule, the 20 mm and the rounding are assumed: the sources only ask for "a route and a length".

**Verification.** Core tests measure fixed and moving ends. A shell test wires the toaster as in step 20.
