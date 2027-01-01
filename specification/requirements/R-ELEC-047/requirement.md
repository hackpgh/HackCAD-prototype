---
id: R-ELEC-047
title: Printable build sheet
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 47
source: [F-ELEC-8.C1, F-ELEC-8.C2, F-ELEC-8.AC1, F-ELEC-8.AC2, F-ELEC-8.AC3, F-ELEC-8.AC4, F-ELEC-8.AC5, SRC-21#p13, SRC-28#p11]
requires: [R-ELEC-006, R-ELEC-018]
constrained_by: [A-ELEC-1, A-DRW-1, A-XCH-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-08.E1, SCR-ELEC-08.E2, SCR-ELEC-08.E3, SCR-ELEC-08.E4, SCR-ELEC-08.E5, SCR-ELEC-08.E6, SCR-ELEC-08.E7, SCR-ELEC-08.E8, SCR-ELEC-08.E9, SCR-ELEC-08.E10, SCR-ELEC-08.E11, SCR-ELEC-08.S1, SCR-ELEC-08.S2, SCR-ELEC-08.S3, SCR-ELEC-08.I1, SCR-ELEC-08.I2, SCR-ELEC-08.A1, UXR-ELEC-004]
hash: 069cdd572c9a
pins: [specification@0.21.4]
refs: [A-DRW-1, A-ELEC-1, A-UI-1, A-XCH-1]
---

C1: A-DRW-1 MUST lay out for any milled board or proto board a sheet with the top view and the underside view at 1:1, the underside mirrored left to right with readable text.
C2: A-DRW-1 MUST show parts, designators and wires or jumpers in the top view, and copper, bridges, cuts and pads in the underside view.
C3: A-ELEC-1 MUST order the assembly by the part's class in the library (jumpers, sockets and modules in sockets, resistors, diodes and LEDs, switches, sensors, then all others by height), and within a class by designator number.
C4: A-ELEC-1 MUST list jumpers and wires with name, length in inches and millimetres and colour, strip cuts with strip and hole, holes grouped by diameter with what they are for, and parts to buy with quantity and value.
C5: A-XCH-1 MUST write the sheet as a PDF whose 50 mm scale bar measures 50.0 ± 0.1 mm in the file.
C6: A-UI-1 MUST print at 100% without fitting to the page, on Letter or A4.
C7: A-DRW-1 MUST spread a view that is larger than the paper over several pages with 10 mm of overlap and alignment marks.
C8: A-ELEC-1 MUST put the number of unmade connections on the sheet when there are any, and leave out lists that are empty.
V1: The night light's sheet has the order J1, U1, R1, R2, D1, S1, LDR1, and lists 12 holes of 0.9 mm and 30 of 1.0 mm.
