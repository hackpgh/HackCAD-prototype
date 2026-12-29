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
pins: [specification@0.21.3]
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
<!-- file: TC-1.md -->
---
id: TC-1
title: Nano across the channel
verifies: [C1, C2, C3]
---

GoogleTest.
Given an empty half breadboard and an Arduino Nano (2 × 15 pins, rows 15.24 mm apart), when it is placed with its rows in d and h at columns 1 to 15, then all 30 pins report good holes and the placement succeeds.
When it is tried at column 17, then pins past column 30 make the reason `off_board`.
When a second Nano is tried at columns 10 to 24 in the same rows, then the reason is `hole_used` for 12 pins.
When a 14-pin chip with rows 7.62 mm apart is tried with both rows between a and e, then the reason is `not_straddling`; every refused try leaves the layout byte-identical.
<!-- file: TC-2.md -->
---
id: TC-2
title: Shorted part and lead stretch
verifies: [C2, C4, C5]
---

GoogleTest.
Given R1 in the parts-to-place list with a lead span of 0.2 to 1.2 in, when both leads are in column 18 rows a and e, then the reason is `shorted` with column 18.
When its leads are in a18 and a22, then it is placed, its span is 4 holes, and the list no longer holds R1; one undo puts it back.
When the second lead is asked to go to a31 or to a19, then the request is refused (off the board, and shorter than the shortest span).
<!-- file: TC-3.md -->
---
id: TC-3
title: What the member sees (S9 steps 2 and 3)
verifies: [C6, C7, C8]
---

Qt Test.
Given the breadboard view, when a Nano is dragged to columns 1 to 15, then the hovered state lists 30 good holes, the marks update within 50 ms of the pointer event, and after the drop the panel reads "All 30 legs land in free holes".
When R1 is dragged upright over column 18, then the ghost state is "not allowed" and the pointer text is "Both leads of R1 are in column 18, so it does nothing."; releasing the mouse adds nothing.
When R1 is dropped across columns 18 to 22 and "220 Ω" is typed, then the panel shows 220 Ω, "R1 · 4 holes" and holes a18 and a22.
<!-- file: prose.md -->
**Requirement.** A part dragged over a proto board snaps to the holes. While it moves, every hole under its legs shows whether it is good (green ring with a tick) or bad (red ring with a cross).

A position is not allowed, and the drop is refused, when:

- a leg is off the board;
- a hole is already in use;
- a two-row part such as a chip does not straddle the centre channel;
- two legs that must stay apart land in holes that are joined, so the part would be shorted.

The ghost then turns red and one sentence says why: "Both leads of R1 are in column 18, so it does nothing." The marks follow the pointer within 50 ms.

Resistors, diodes and other two-lead parts stretch: the second lead can go to any hole within the part's shortest and longest lead span. The span is shown, for example "R1 · 4 holes" from column 18 to column 22. Parts can also be picked from the Parts to place list, which empties as they land. The panel confirms the result, for example "All 30 legs land in free holes".

**Rationale.** Standing a resistor in one column is the most common breadboard mistake, and catching it before the drop worked best in the tutorial review (SRC-21#p16). The 50 ms figure is assumed.

**Verification.** Core tests try each reason with a Nano, a resistor and an LED. Shell tests replay steps 2 to 4 of the night light tutorial.
