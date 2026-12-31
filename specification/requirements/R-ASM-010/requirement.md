---
id: R-ASM-010
title: Bill of materials by process
status: active
version: pending
rev: 4
page: REQ.ASM
slot: reqs
order: 10
source: [F-ASM-3.AC3, F-ASM-3.AC4, F-ASM-3.AC5, F-ASM-3.C3, F-ASM-3.C4]
constrained_by: [A-ASM-1, A-DRW-1, A-XCH-1]
design: [SCR-ASM-03.E1, SCR-ASM-03.E2, SCR-ASM-03.E3, SCR-ASM-03.E4, SCR-ASM-03.E5, SCR-ASM-03.S2, SCR-ASM-03.S3, SCR-ASM-01.E6]
requires: [R-ASM-002]
hash: 8ff693d2b669
pins: [specification@0.21.4]
refs: [A-ASM-1, A-DRW-1, A-UI-1, A-XCH-1, R-ELEC-031]
---

C1: A-ASM-1 MUST group parts under Print, Cut, Laser, CNC, Cast and Buy by their process, adding equal parts together across sub-assemblies.
C2: A-ASM-1 MUST leave out reference bodies and parts inserted in Reference mode.
C3: A-ASM-1 MUST name the drawn parts that are not placed while others are, and the parts that have no shape, instead of leaving them out silently.
C4: A-ASM-1 MUST list cut length for stock parts, and the length to buy of an open belt with its spare.
C5: A-DRW-1 MUST print the list with the cut list on one Letter or A4 page for up to 35 rows at 9 pt or more.
C6: A-DRW-1 MUST repeat the group's heading on further pages.
C7: A-XCH-1 MUST write the same rows as CSV with a header row.
C8: A-XCH-1 MUST write text that begins with =, +, - or @ so that a spreadsheet does not run it as a formula.
C9: A-UI-1 MUST filter the tree of the Assembly tab by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.
C10: A-ASM-1 MUST count the placings of a part in one way for the parts list, the cut list, the lumber order, the sheet layout, the plan set, the print quantities and the export by process: each placing, mirrored and patterned copies and those in sub-assemblies included, a copy inside a part times the placings of its part, and each part once while nothing is placed.
C11: A-ASM-1 MUST count each wire of R-ELEC-031 once, however often its parts or their sub-assembly are placed, as the circuit has each part once, and name the parts that are placed more than once and have wires.
V1: The camera slider's list shows the 600 mm rail under Cut, on one page.
