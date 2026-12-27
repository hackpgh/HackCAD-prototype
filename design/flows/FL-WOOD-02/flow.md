---
id: FL-WOOD-02
title: Cabinet with drawers, and a wide top
status: active
version: 0.17.3
rev: 1
maturity: draft
area: WOOD
serves: [F-WOOD-4]
realizes: [UC-WOOD-02]
hash: da57632c6895
pins: [definition@0.12.3]
refs: [DLG-WOOD-01, SCR-WOOD-05]
---

N1: start "The member clicks Cabinet" [DLG-WOOD-01] → N2
N2: action "In DLG-WOOD-01 the member types width, depth and height, and clicks OK" [DLG-WOOD-01] → N11
N3: decision "a panel must differ?" → N9 "yes" | N4 "no"
N4: action "The member hovers the panel list and sees each panel light up" → N5
N5: action "With the cabinet selected the member clicks Add drawers; sets 3, Graduated and the slides" [DLG-WOOD-01] → N6
N6: decision "the slides are too long?" → N10 "yes" | N7 "no"
N7: action "The member clicks Panel from boards; in SCR-WOOD-05 sets 44 × 22 and boards…" [SCR-WOOD-05] → N8
N8: end "Panels, boxes, fronts and boards, each a part with its stock, follow the…"
N9: end "Edit panel changes only that one"
N10: end "the next shorter one is offered"
N11: decision "no room inside?" → N12 "yes" | N3 "no"
N12: action "It is refused with the smallest size that works; the member types another" [DLG-WOOD-01] → N2
