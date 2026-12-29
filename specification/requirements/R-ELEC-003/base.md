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
pins: [specification@0.21.3]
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
<!-- file: TC-1.md -->
---
id: TC-1
title: Holes and groups per type
verifies: [C1, C2, C3, C4]
---

GoogleTest.
Given each library type, then full has 830 holes in 130 groups, half 400 in 64, and mini 170 in 34.
And on the half board, hole c19 is joined to a19, b19, d19, e19 only; h19 to f19, g19, i19, j19 only; the distance from e19 to f19 is 7.62 mm.
And a 24 × 18 perfboard has 432 groups, a 24 × 18 stripboard 18 groups of 24 holes, and a bus-pattern board of 30 columns 64 groups.
<!-- file: TC-2.md -->
---
id: TC-2
title: Size limits
verifies: [C5]
---

GoogleTest.
When a perfboard of 100 × 100 or 1 × 1 holes is created, then it succeeds.
When a perfboard of 0 × 10 or 101 × 10 holes, or a bus-pattern board of 101 columns, is created, then the result is `size_out_of_range` and the project is unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: Several layouts and the rails
verifies: [C6, C7]
---

GoogleTest.
Given the night-light circuit placed on a half breadboard, when a 24 × 18 perfboard is added, then it lists all parts as parts to place and has no wires, the breadboard is unchanged, and the netlist still has 10 connections.
Given the same circuit before any layout, when a half breadboard is added, then its top rails carry 5V and GND and its bottom rails carry no net.
<!-- file: TC-4.md -->
---
id: TC-4
title: Add a half breadboard (S9 step 1)
verifies: [C8]
---

Qt Test.
Given a new Electronics project, when Board, Proto board, Half breadboard and Add board are clicked, then the Breadboard view opens with 30 columns and the tree shows Netlist and Breadboard layout.
Given the dialog with Perfboard chosen, then Columns reads 24 and Rows 18; when Columns is set to 101, then Add board is disabled and the field shows "Use 1 to 100 holes."
<!-- file: prose.md -->
**Requirement.** The library offers four kinds of proto board, all with holes 0.1 in (2.54 mm) apart.

| Type | Size | Joined inside |
|---|---|---|
| Breadboard, full | 63 columns, 830 holes | five holes per column on each side of the channel; four rails |
| Breadboard, half | 30 columns, 400 holes | the same |
| Breadboard, mini | 17 columns, 170 holes | the same, without rails |
| Perfboard | 1–100 × 1–100 holes, 24 × 18 to start | nothing, every pad is separate |
| Stripboard | the same | one strip per row, along the columns |
| Bus-pattern board | 1–100 columns | like a breadboard with rails, but soldered |

The two halves of a breadboard are 7.62 mm apart (from row e to row f), so a chip or an Arduino Nano can straddle the channel. Sizes outside the limits are refused, and the dialog keeps Add board disabled.

A project can hold several layouts of the same circuit. Each has its own placements and wires, and each starts with the circuit's parts listed under Parts to place. On a new breadboard the top + rail takes the main supply net and the top − rail the main ground net, when the circuit has them. Other rails have no net until something gives them one.

**Rationale.** The map of joined holes is what makes the shorted-part warning, the hover help and the count of open connections possible. The hole counts are those of common boards and are assumed, as are the size limits and the 24 × 18 start size. Some full-size breadboards have rails that are split in the middle; the library's is not.

**Verification.** Core tests count holes and groups for each type and check spacing. A shell test adds a half breadboard through the dialog as in step 1 of the night light tutorial.
