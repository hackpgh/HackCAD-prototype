---
id: FL-DRAW-02
title: Change the model and bring the sheet along
status: active
version: 0.16.7
rev: 0
maturity: draft
area: DRAW
serves: [F-DRW-1]
realizes: [UC-DRAW-02]
hash: 0157904bc369
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member changes the model and returns to the Drawing tab" [SCR-DRAW-01] → N2
N2: action "On SCR-DRAW-01 the views and values have changed already" [SCR-DRAW-01] → N3
N3: decision "the model fails to rebuild?" → N8 "yes" | N4 "no"
N4: action "The member looks at anything amber" → N5
N5: decision "nothing is amber?" → N9 "yes" | N6 "no"
N6: action "The member clicks an amber dimension and picks another edge, or removes it" → N7
N7: end "The sheet matches the model, with no silent losses"
N8: end "the sheet keeps its last good views and says so"
N9: end "there is nothing to do"
