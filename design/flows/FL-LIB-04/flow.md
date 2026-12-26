---
id: FL-LIB-04
title: Suggest a change to a shared part
status: active
version: 0.17.1
rev: 1
maturity: draft
area: LIB
serves: [F-LIB-3]
realizes: [UC-LIB-04]
hash: 17aeba1c85a7
pins: [definition@0.12.1]
refs: [DLG-LIB-04, SCR-LIB-01]
---

N1: start "The member opens the part's card (SCR-LIB-01) and clicks Suggest change" [SCR-LIB-01] → N2
N2: action "The member writes what should change, and attaches a changed copy if there is…" → N3
N3: decision "no text?" → N8 "yes" | N4 "no"
N4: action "The member clicks Send" → N5
N5: action "The owner sees the suggestion on the card and opens it (DLG-LIB-04)" [DLG-LIB-04] → N6
N6: action "The owner saves the attached copy as a project and publishes it as a new version, or closes the suggestion with a reply" → N7
N7: end "The suggestion is kept with the part; the part itself changes only when its…"
N8: end "Send is off"
