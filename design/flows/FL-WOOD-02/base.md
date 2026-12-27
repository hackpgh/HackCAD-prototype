---
id: FL-WOOD-02
title: Cabinet with drawers, and a wide top
status: active
version: 0.16.7
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-4]
realizes: [UC-WOOD-02]
hash: 96a3b15938b4
pins: [definition@0.11.1]
---

N1: start "The member clicks Cabinet" [DLG-WOOD-01] → N2
N2: action "In DLG-WOOD-01 the member types width, depth and height, and clicks OK" [DLG-WOOD-01] → N3
N3: decision "a panel must differ?" → N9 "yes" | N4 "no"
N4: action "The member hovers the panel list and sees each panel light up" → N5
N5: action "The member clicks the front opening, then Drawers; sets 3, Graduated and the…" → N6
N6: decision "the slides are too long?" → N10 "yes" | N7 "no"
N7: action "The member clicks Panel from boards; in SCR-WOOD-05 sets 44 × 22 and boards…" [SCR-WOOD-05] → N8
N8: end "Panels, boxes, fronts and boards, each a part with its stock, follow the…"
N9: end "Edit panel changes only that one"
N10: end "the next shorter one is offered"
<!-- file: prose.md -->

<!-- no newline -->
