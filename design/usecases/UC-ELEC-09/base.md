---
id: UC-ELEC-09
title: Place a part from the case
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-28#p19, SRC-16#p30, SRC-19#p7, SRC-19#p27]
persona: all
serves: [F-ELEC-5]
realizes: [F-ELEC-5.UC-3, F-ELEC-5.UC-4]
satisfies: [F-ELEC-5.AC7, F-ELEC-5.AC8, F-ELEC-5.AC9, F-ELEC-5.AC10]
screens: [SCR-ELEC-02]
maturity: draft
hash: 658840bb6121
pins: [definition@0.3.0, design@0.4.8]
---

G1: Make a screen or button sit exactly at its opening.
P1: The project has a case with openings and a board with the part.
T1: The member selects the display on the board.
S1: The member clicks Place from case; the case's openings light up.
S2: The member clicks the screen window; the display is centred on it and its chip reads Case → Part.
S3: The member does the same for the D-pad and the buttons.
X1: S2 — the part's position should decide instead → the member clicks the arrow; the chip reads Part → Case and the opening follows the part.
X2: X1 — the case already depends on that part in another way → the change is refused with the reason.
X3: P1 — there is no case yet → the case outline ghost is shown around the board while the controls are placed.
X4: P1 — the member wants a finished start → the Handheld sample from the gallery opens as a copy with all of this done.
O1: The parts are positioned from the case and stay there when auto layout runs.
<!-- file: prose.md -->
A case can be designed first and the board fitted to it, or the other way round. The chip always says which one drives.
