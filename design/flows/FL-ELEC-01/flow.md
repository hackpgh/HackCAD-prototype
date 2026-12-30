---
id: FL-ELEC-01
title: Get a board into the project
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p4, SRC-19#p5, SRC-16#p22]
serves: [F-ELEC-1, F-ELEC-2]
realizes: [UC-ELEC-02]
maturity: draft
hash: a75952b06c8f
pins: [definition@0.12.4, design@0.17.4]
---

N1: start "Board" [DLG-ELEC-01] → N2
N2: decision "Who makes the board?" → N3 "I mill it here" | N8 "a fab house, from KiCad"
N3: action "Draw outline, place parts" [SCR-ELEC-02] → N4
N4: action "Route with Assist or by hand" [SCR-ELEC-02] → N5
N5: gate "Design check clean?" [SCR-ELEC-02] → N6 "yes" | N4 "no"
N6: action "Board to 3D" [SCR-ELEC-02] → N7
N7: action "Mill this board" [SCR-ELEC-02] → N11
N8: decision "Can the file be read?" [DLG-ELEC-01] → N10 "yes" | N9 "no"
N9: action "Export STEP in KiCad and link it" [DLG-ELEC-01] → N8
N10: action "Linked read-only board" [SCR-ELEC-04] → N11
N11: end "Board ready for a case"
