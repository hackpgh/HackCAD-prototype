---
id: FL-ELEC-09
title: Place a part from the case
status: active
version: pending
rev: 1
maturity: draft
area: ELEC
serves: [F-ELEC-5]
realizes: [UC-ELEC-09]
hash: 80f8ded08b9b
pins: [definition@0.12.4]
refs: [SCR-ELEC-02]
---

N1: start "The member selects the display on the board" [SCR-ELEC-02] → N2
N2: action "The member clicks Place from case; the case's openings light up" → N3
N3: action "The member clicks the screen window; the display is centred on it and its…" → N4
N4: decision "the part's position should decide instead?" → N7 "yes" | N5 "no"
N5: action "The member does the same for the buttons and the stick" → N6
N6: end "The parts are positioned from the case and follow it when it changes"
N7: end "the member clicks the arrow; the chip reads Part → Case and the opening…"
