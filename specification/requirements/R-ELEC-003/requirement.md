---
id: R-ELEC-003
title: Proto board types and their joined holes
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 3
source: [F-ELEC-3.C2, F-ELEC-3.AC1, F-ELEC-3.AC8, SRC-28#p10]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [DLG-ELEC-01.E1, DLG-ELEC-01.E4, DLG-ELEC-01.E5, DLG-ELEC-01.E7, DLG-ELEC-01.S1, DLG-ELEC-01.S2, DLG-ELEC-01.I1, DLG-ELEC-01.I3, DLG-ELEC-01.I5, SCR-ELEC-01.E2, SCR-ELEC-01.S6]
hash: 3614638e6320
pins: [specification@0.10.28]
---

C1: A-LIB-1 MUST provide breadboards in three sizes with a 2.54 mm hole pitch: full (63 columns, 830 holes), half (30 columns, 400 holes) and mini (17 columns without rails, 170 holes).
C2: A-ELEC-1 MUST join on a breadboard the holes a to e of each column, the holes f to j of each column, and the holes of each power rail, and nothing else.
C3: A-ELEC-1 MUST place rows e and f of a breadboard 7.62 mm apart across the centre channel.
C4: A-ELEC-1 MUST treat every pad of a perfboard as separate, every copper strip of a stripboard as joined along its columns, and a bus-pattern board as joined like a breadboard of the same columns with rails.
C5: A-ELEC-1 MUST accept 1 to 100 columns and 1 to 100 rows for perfboard and stripboard, and 1 to 100 columns for a bus-pattern board, and refuse other sizes with the error `size_out_of_range`.
C6: A-ELEC-1 MUST allow any number of layouts in a project, each with its own placements and wires over the one netlist, and list parts that a layout does not yet hold as parts to place.
C7: A-ELEC-1 MUST give the top + rail of a new breadboard or bus-pattern board the supply net with the most pins and the top − rail the ground net with the most pins when those nets exist, and leave all other rails without a net until the member or a part gives them one.
C8: A-UI-1 MUST offer the four types with their thumbnails in the Add board dialog, with Columns 24 and Rows 18 as the starting size of the types that can be resized, and keep Add board disabled until the size is valid.
V1: A half breadboard has 400 holes in 64 joined groups; a 24 × 18 perfboard has 432 groups and a 24 × 18 stripboard has 18.
