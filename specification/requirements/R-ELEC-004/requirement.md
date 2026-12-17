---
id: R-ELEC-004
title: Placing parts on the holes
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 4
source: [F-ELEC-3.C3, F-ELEC-3.C4, F-ELEC-3.AC2, F-ELEC-3.AC3, SRC-28#p10]
requires: [R-ELEC-003]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E3, SCR-ELEC-01.E4, SCR-ELEC-01.E6, SCR-ELEC-01.E7, SCR-ELEC-01.S1, SCR-ELEC-01.I2, SCR-ELEC-01.I3, SCR-ELEC-01.A1, UXR-ELEC-002, UXR-ELEC-003]
hash: 8677db4ae310
pins: [specification@0.10.15]
---

C1: A-ELEC-1 MUST snap a part being placed so that its first pin is on the nearest hole, and report for each pin the hole it lands in and whether that hole is good.
C2: A-ELEC-1 MUST report a placement as not allowed with one of these reasons: `off_board`, `hole_used`, `not_straddling` (a two-row part with both rows in the same half of a breadboard), or `shorted` (two pins that the part does not join inside land in one joined group).
C3: A-ELEC-1 MUST refuse to place a part while its placement is not allowed, and leave the layout unchanged.
C4: A-ELEC-1 MUST let the second lead of a two-lead part go to any hole whose distance lies within the library part's shortest and longest lead span, and record the span in holes.
C5: A-ELEC-1 MUST place the part on the layout and take it off the parts-to-place list, or add it to the netlist when it is new, as one command.
C6: A-REND-1 MUST draw good holes with a green ring and a tick, bad holes with a red ring and a cross, and the whole ghost red when the placement is not allowed, within 50 ms of the pointer moving to another hole.
C7: A-UI-1 MUST show the reason in words beside the ghost, naming the part and the column or hole, for example "Both leads of R1 are in column 18, so it does nothing."
C8: A-UI-1 MUST show the placed part's value, span and holes in the panel, and for a new part how many legs land in free holes.
V1: R1 with both leads in one column cannot be dropped; across columns 18 to 22 it can, and its span reads 4 holes.
