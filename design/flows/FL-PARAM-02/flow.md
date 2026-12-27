---
id: FL-PARAM-02
title: Change one value and let the model follow
status: active
version: 0.17.3
rev: 1
maturity: draft
area: PARAM
serves: [F-PRM-1, F-PRM-2]
realizes: [UC-PARAM-01]
hash: 164162bff857
pins: [definition@0.12.3]
refs: [DLG-PARAM-02, SCR-PARAM-01]
---

N1: start "The member clicks Parameters on the toolbar" [SCR-PARAM-01] → N2
N2: action "Click + Add, type travel and 500, then press Enter. The next empty row is…" [SCR-PARAM-01] → N3
N3: action "Add rail_len with the formula travel + 100. The row shows 600" → N4
N4: decision "the formula loops back?" → N11 "yes" | N5 "no"
N5: action "Later, change travel to 1000. Every use updates, and the status bar says how…" → N6
N6: decision "a printer or material value is clicked?" → N12 "yes" | N7 "no"
N7: decision "the new value breaks a feature?" → N13 "yes" | N8 "no"
N8: action "Hover travel to see where it is used; click a use to go there" → N9
N9: decision "a parameter in use is deleted?" → N14 "yes" | N10 "no"
N10: end "The value is stored once, and every dimension, distance and count that names…"
N11: end "the field stays open and names the loop: 'a → b → a'"
N12: end "it is read-only; a stock value links to its stock, the link of a printer value is off for now"
N13: end "the value is kept, and that feature turns red in the history"
N14: end "DLG-PARAM-02 asks what replaces it"
