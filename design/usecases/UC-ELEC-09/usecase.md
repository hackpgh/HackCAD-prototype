---
id: UC-ELEC-09
title: Place a part from the case
status: active
version: pending
rev: 2
area: ELEC
source: [SRC-28#p19, SRC-16#p30, SRC-19#p7, SRC-19#p27]
persona: all
serves: [F-ELEC-5]
realizes: [F-ELEC-5.UC-3, F-ELEC-5.UC-4]
satisfies: [F-ELEC-5.AC7, F-ELEC-5.AC8, F-ELEC-5.AC9, F-ELEC-5.AC10]
screens: [SCR-ELEC-02]
flow: FL-ELEC-09
maturity: draft
hash: 4cf253d8b31d
pins: [definition@0.12.4]
---

G1: Make a screen or button sit exactly at its opening.
P1: The project has a case with openings and a board with the part.
T1: The member selects the display on the board.
S1: The member clicks Place from case; the case's openings light up.
S2: The member clicks the screen window; the display is centred on it and its chip reads Case → Part.
S3: The member does the same for the buttons and the stick.
X1: S2 — the part's position should decide instead → the member clicks the arrow; the chip reads Part → Case and the opening follows the part, when it was cut from a sketch of its own.
X2: X1 — the case already depends on that part in another way → the change is refused with both names.
X3: P1 — there is no case yet → the case outline ghost is shown around the board while the controls are placed.
X4: P1 — the member wants a finished start → the Handheld sample from the gallery opens as a copy with all of this done.
X5: S2 — the opening is changed so much later that it is no longer found → the part stays where it is, and the panel offers to pick an opening again.
O1: The parts are positioned from the case, follow it when it changes, and are not dragged away by accident.
