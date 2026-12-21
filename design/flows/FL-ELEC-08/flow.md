---
id: FL-ELEC-08
title: Keep a case in step with KiCad
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ELEC
serves: [F-ELEC-1]
realizes: [UC-ELEC-08]
hash: 3106d9802e9c
pins: [definition@0.11.1]
---

N1: start "The member saves the board in KiCad" [SCR-ELEC-04] → N2
N2: action "HackCAD reloads the board, and the banner in SCR-ELEC-04 says what changed" [SCR-ELEC-04] → N3
N3: decision "the file was moved or deleted?" → N10 "yes" | N4 "no"
N4: decision "the file is half written or damaged?" → N11 "yes" | N5 "no"
N5: action "The member clicks Show changes and looks at the moved parts" → N6
N6: decision "the member wants to change the board here?" → N12 "yes" | N7 "no"
N7: action "The member checks the case, whose openings have moved with the connectors" → N8
N8: decision "a connector was removed in KiCad?" → N13 "yes" | N9 "no"
N9: end "The board and the case match the KiCad file"
N10: end "the last version stays, and the banner offers Locate file"
N11: end "the last good version stays, and the reload is tried again"
N12: end "Make a copy creates an editable board that no longer follows KiCad"
N13: end "its opening turns red in History and is named in the banner"
