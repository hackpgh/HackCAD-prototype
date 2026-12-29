---
id: R-ELEC-009
title: Trace rules from the milling bit
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 9
source: [F-ELEC-2.C3, F-ELEC-2.AC3, SRC-15#p32, SRC-19#p10, SRC-28#p13]
requires: [R-ELEC-008]
constrained_by: [A-ELEC-1, A-PROF-1, A-UI-1]
design: [SCR-ELEC-02.E6, SCR-ELEC-02.S2, DLG-ELEC-02.E3]
hash: 8e0ea11c1dce
pins: [specification@0.21.3]
refs: [A-ELEC-1, A-UI-1]
---

C1: A-ELEC-1 MUST work out the cut width of a V-bit as tip width + 2 × depth × tan(half the bit angle), and of an end mill as its diameter.
C2: A-ELEC-1 MUST set the smallest clearance to the larger of 0.4 mm and twice the cut width, rounded up to the next 0.05 mm.
C3: A-ELEC-1 MUST set the smallest trace width by the same rule as the clearance, and the starting trace width to the larger of 0.6 mm and that smallest width.
C4: A-ELEC-1 MUST work the rules out again when the bit or its cutting depth changes, set a typed value that the new bit cannot make to the smallest one, and report traces that no longer meet the rules without changing them.
C5: A-ELEC-1 MUST accept larger values typed by the member and refuse smaller ones with the error `below_bit_minimum` and the smallest value allowed.
C6: A-ELEC-1 MUST use 0.6 mm width and 0.4 mm clearance, marked as not checked against a bit, while no bit is chosen.
C7: A-UI-1 MUST show the rules with the bit and depth they come from.
C8: A-ELEC-1 MUST keep the bit with the board: its kind (V-bit or end mill), the angle and tip width of a V-bit or the diameter of an end mill, and the cutting depth, as the member types them.
V1: A 30° V-bit with a 0.1 mm tip at 0.1 mm depth gives 0.6 mm traces and 0.4 mm clearance; a 60° bit with a 0.2 mm tip at 0.15 mm gives 0.75 mm for both.
