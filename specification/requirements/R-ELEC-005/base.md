---
id: R-ELEC-005
title: Joined holes shown on hover
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 5
source: [F-ELEC-3.C5, F-ELEC-3.AC4, SRC-28#p10]
requires: [R-ELEC-004]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E5, SCR-ELEC-01.A1]
hash: 1011e192f6bd
pins: [specification@0.21.3]
---

C1: A-ELEC-1 MUST return for any hole all holes joined to it by the board itself, by solder bridges and by uncut strip, without following wires.
C2: A-ELEC-1 MUST return with them the pins and wire ends in those holes and the name of their net, or no name when they have none.
C3: A-REND-1 MUST light up those holes while the pointer is on the hole and stop when it leaves.
C4: A-UI-1 MUST show a tooltip that names the group in words and lists its parts, in the form "Column 19, rows f–j: LDR1 leg, R2 leg", followed by the net name if there is one.
C5: A-UI-1 MUST announce the same text when the hole is reached with the keyboard.
V1: Hovering g19 on the night-light breadboard lights f19 to j19 and lists LDR1 and R2.
<!-- file: TC-1.md -->
---
id: TC-1
title: Groups for each kind of board
verifies: [C1, C2]
---

GoogleTest.
Given the night-light parts with LDR1 from h19 to h21 and R2 from i19 to the top − rail, when g19 is asked for, then the holes are f19 to j19, the pins are LDR1 and R2, and the net is A0.
Given a 24 × 18 stripboard with a cut at column 10 of strip 3, when hole 12 of strip 3 is asked for, then the holes are columns 11 to 24 of that strip.
Given a perfboard with a bridge between two adjacent pads, then each returns both pads; given a wire between two other pads, then each returns only itself.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tooltip (S9 step 4)
verifies: [C3, C4, C5]
---

Qt Test.
Given the same breadboard, when the pointer is over g19, then five holes are lit and the tooltip is "Column 19, rows f–j: LDR1 leg, R2 leg · A0".
When the pointer leaves the board, then no hole is lit.
When the hole cursor is moved to g19 with the arrow keys, then the accessible text is the same string.
<!-- file: prose.md -->
**Requirement.** Pointing at any hole lights up every hole joined to it: the five holes of a half column, a rail, a piece of strip between two cuts, or pads joined by solder bridges. Wires are not followed, because they lead to other holes that can be pointed at themselves.

A tooltip says which holes these are and what is plugged into them: "Column 19, rows f–j: LDR1 leg, R2 leg". If the holes belong to a net, its name is added. Moving to a hole with the arrow keys gives the same text to a screen reader.

**Rationale.** The proposals call this the most useful single aid for breadboard work (SRC-28#p10): members see how a breadboard is wired inside without having to learn it first.

**Verification.** A core test checks the group for a breadboard column, a rail, a cut strip and bridged pads. A shell test repeats step 4 of the night light tutorial.
