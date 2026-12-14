---
id: FL-ELEC-04
title: Wire a moving or unsafe part
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-27#p20, SRC-23#p12]
serves: [F-ELEC-6, F-ELEC-7]
realizes: [UC-ELEC-06]
maturity: draft
hash: 6cd6003b90a1
pins: [definition@0.2.0]
---

N1: start "Wiring" [SCR-ELEC-06] → N2
N2: action "Preset, click or paste connections" [SCR-ELEC-06] → N3
N3: decision "Does one end move?" → N4 "yes" | N6 "no"
N4: decision "How does the cable travel?" [SCR-ELEC-06] → N5 "cable chain" | N6 "free cable"
N5: action "Size the chain from travel and bend" [SCR-ELEC-09] → N6
N6: gate "Design check clean?" [SCR-ELEC-09] → N7 "yes" | N2 "no"
N7: action "Export pins or config" [DLG-ELEC-05] → N8
N8: end "Bench and firmware agree"
