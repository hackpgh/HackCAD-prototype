---
id: FL-ELEC-02
title: Wire the next connection
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p7]
serves: [F-ELEC-3]
realizes: [UC-ELEC-03]
maturity: draft
hash: fa0e8eff7062
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "Wire (W)" [SCR-ELEC-01] → N2
N2: decision "Connections left?" → N3 "yes" | N9 "none"
N3: action "Light up the next two strips" [SCR-ELEC-01] → N4
N4: decision "What does the member do?" → N5 "clicks two holes" | N6 "Tab" | N9 "Esc"
N5: decision "Would it join two named nets?" → N7 "yes" | N8 "no"
N6: action "Move to the following connection" → N3
N7: action "Refuse and name both nets" [SCR-ELEC-01] → N3
N8: action "Add the wire and tick its row" [SCR-ELEC-01] → N2
N9: end "Status block shows the count"
