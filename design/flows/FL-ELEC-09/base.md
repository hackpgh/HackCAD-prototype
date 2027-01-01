---
id: FL-ELEC-09
title: Place a part from the case
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ELEC
serves: [F-ELEC-5]
realizes: [UC-ELEC-09]
hash: 7d86c0742196
pins: [definition@0.11.1]
---

N1: start "The member selects the display on the board" [SCR-ELEC-02] → N2
N2: action "The member clicks Place from case; the case's openings light up" → N3
N3: action "The member clicks the screen window; the display is centred on it and its…" → N4
N4: decision "the part's position should decide instead?" → N7 "yes" | N5 "no"
N5: action "The member does the same for the D-pad and the buttons" → N6
N6: end "The parts are positioned from the case and stay there when auto layout runs"
N7: end "the member clicks the arrow; the chip reads Part → Case and the opening…"
<!-- file: prose.md -->

<!-- no newline -->
