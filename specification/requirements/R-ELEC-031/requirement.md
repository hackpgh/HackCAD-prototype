---
id: R-ELEC-031
title: Wiring list with lengths
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 31
source: [F-ELEC-6.C1, F-ELEC-6.C3, F-ELEC-6.AC2, SRC-22#p18, SRC-23#p12, SRC-24#p21, SRC-27#p20]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-ASM-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-06.E1, SCR-ELEC-06.E4, SCR-ELEC-06.E5, SCR-ELEC-06.E7, SCR-ELEC-06.S1, SCR-ELEC-06.I1, SCR-ELEC-06.I2, SCR-ELEC-06.I3, SCR-ELEC-06.I4, SCR-ELEC-06.A1]
hash: 5c0d9b1b66c8
pins: [specification@0.21.4]
refs: [A-ASM-1, A-ELEC-1, A-REND-1]
---

C1: A-ELEC-1 MUST list every connection between two separate parts of the model that is not made on a board or proto board, with both pins, the net and the length.
C2: A-ELEC-1 MUST add a row and its connection in the netlist when a member picks two pins, and remove both when the row is deleted.
C3: A-ELEC-1 MUST measure a wire along its route: from pin to pin along the faces of the body between them when they share one, or otherwise straight, plus 20 mm at each end; a part that is not placed in the model gives no length until one is typed.
C4: A-ELEC-1 MUST take the longest distance over the full travel when a joint moves one end, and name a joint that slides without a limit, which the length cannot reckon with.
C5: A-ELEC-1 MUST let a typed length replace the measured one, marked as typed, until the member clears it.
C6: A-ASM-1 MUST list wires in the BOM by net colour with each length raised by 10% and rounded up to the next 10 mm, and write them to `wiring-list.csv` in the export by process.
C7: A-REND-1 MUST draw the wires as thin lines in their net's colour that can be hidden and are never exported or checked for collisions.
V1: A wire measured at 420 mm is listed as 420 mm and stands in the BOM as 470 mm.
