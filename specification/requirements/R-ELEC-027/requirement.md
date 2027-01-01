---
id: R-ELEC-027
title: Port openings, finger notch and vents
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 27
source: [F-ELEC-5.C3, F-ELEC-5.AC2, F-ELEC-5.AC3, F-ELEC-5.AC4, SRC-15#p28, SRC-19#p18, SRC-27#p21]
requires: [R-ELEC-026]
constrained_by: [A-EVAL-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-03.E7, DLG-ELEC-03.E8, DLG-ELEC-03.E9, DLG-ELEC-03.S4, DLG-ELEC-03.A1, DLG-ELEC-04.E7, DLG-ELEC-04.E9, DLG-ELEC-04.E10]
hash: 7119453fbaa3
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-EVAL-1]
---

C1: A-EVAL-1 MUST cut an opening for each port whose front lies within 3 mm of the inside of a wall it faces, as a rectangle 1 mm larger on every side than the port; a port whose height is not known MUST be listed without an opening.
C2: A-EVAL-1 MUST do the same for a shell that the member modelled, through Cutout with Openings for set to Ports, a board and a shell picked; the wall is measured where the port points at it.
C3: A-ELEC-1 MUST list ports that are further from the wall as not reaching it, with the distance, and leave them without an opening.
C4: A-EVAL-1 MUST leave out the opening of a port that the member has turned off.
C5: A-EVAL-1 MUST move an opening with its port when the board or the part moves.
C6: A-EVAL-1 MUST add, when asked for on a card socket, a half-round finger notch 12 mm wide and 6 mm deep, centred on the opening.
C7: A-EVAL-1 MUST cut vent slots 2 mm wide and 2 mm apart in the lid over each part that runs warm, covering its outline, unless they are turned off.
V1: A USB-C port of 9 × 3.2 mm gets an opening of 11 × 5.2 mm that follows it when it moves.
