---
id: FL-ELEC-03
title: From breadboard to a clean board
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p9, SRC-21#p10, SRC-21#p11, SRC-21#p12]
serves: [F-ELEC-4, F-ELEC-2]
realizes: [UC-ELEC-04]
maturity: draft
hash: ad2ef5fa5c3b
pins: [definition@0.12.4, design@0.17.4]
---

N1: start "Promote" [DLG-ELEC-02] → N2
N2: decision "Do the parts fit the blank?" → N3 "yes" | N1 "no, pick another"
N3: action "Place parts, then route" [SCR-ELEC-05] → N4
N4: decision "All connections made?" [SCR-ELEC-05] → N8 "yes" | N5 "no"
N5: decision "What next?" [SCR-ELEC-05] → N3 "Try again" | N6 "Make jumper" | N7 "Route by hand"
N6: action "Add pads and wire" [SCR-ELEC-02] → N8
N7: action "Move parts, Assist" [SCR-ELEC-02] → N8
N8: gate "Overlaps and design check clear?" [SCR-ELEC-02] → N9 "yes" | N10 "no"
N10: action "Use a fix on the chip" [SCR-ELEC-05] → N8
N9: end "Mill this board"
