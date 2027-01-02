---
id: R-ELEC-005
title: Joined holes shown on hover
status: active
version: pending
rev: 3
page: REQ.ELEC
slot: reqs
order: 5
source: [F-ELEC-3.C5, F-ELEC-3.AC4, SRC-28#p10]
requires: [R-ELEC-004]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E5, SCR-ELEC-01.A1]
hash: 12d2bd12b831
pins: [specification@0.21.3]
refs: [A-ELEC-1, A-REND-1, A-UI-1]
---

C1: A-ELEC-1 MUST return for any hole all holes joined to it by the board itself, by solder bridges and by uncut strip, without following wires.
C2: A-ELEC-1 MUST return with them the pins and wire ends in those holes and the name of their net, or no name when they have none.
C3: A-REND-1 MUST light up those holes while the pointer is on the hole and stop when it leaves, with a band around the group and larger outlined holes so that the group does not depend on colour, and do so within 16 ms on a full breadboard.
C4: A-UI-1 MUST show a tooltip that names the group in words and lists its parts, in the form "Column 19, rows f–j: LDR1 leg, R2 leg", followed by the net name if there is one, or "free" when nothing is plugged in.
C5: A-UI-1 MUST announce the same text when the hole is reached with the keyboard.
V1: Hovering g19 on the night-light breadboard lights f19 to j19 and lists LDR1 and R2.
