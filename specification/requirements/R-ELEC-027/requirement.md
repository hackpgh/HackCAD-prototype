---
id: R-ELEC-027
title: Port openings, finger notch and vents
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 27
source: [F-ELEC-5.C3, F-ELEC-5.AC2, F-ELEC-5.AC3, F-ELEC-5.AC4, SRC-15#p28, SRC-19#p18, SRC-27#p21]
requires: [R-ELEC-026]
constrained_by: [A-EVAL-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-03.E7, DLG-ELEC-03.E8, DLG-ELEC-03.E9, DLG-ELEC-03.S4, DLG-ELEC-03.A1]
hash: 25af1704e497
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST cut an opening for each port whose front lies within 3 mm of the inside of a wall it faces, with the port's shape made 1 mm larger on every side.
C2: A-EVAL-1 MUST do the same for a shell that the member modelled, through Cutout ▸ Ports with a board and a shell picked.
C3: A-ELEC-1 MUST list ports that are further from the wall as not reaching it, with the distance, and leave them without an opening.
C4: A-EVAL-1 MUST leave out the opening of a port that the member has turned off.
C5: A-EVAL-1 MUST move an opening with its port when the board or the part moves.
C6: A-EVAL-1 MUST add, when asked for on a card socket, a half-round finger notch 12 mm wide and 6 mm deep, centred on the opening.
C7: A-EVAL-1 MUST cut vent slots 2 mm wide and 2 mm apart in the lid over each part that runs warm, covering its outline, unless they are turned off.
V1: A USB-C port of 9 × 3.2 mm gets an opening of 11 × 5.2 mm that follows it when it moves.
