---
id: FL-WOOD-05
title: Cut list, shopping and plans
status: active
version: 0.16.7
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-1, F-WOOD-2, F-WOOD-7]
realizes: [UC-WOOD-05]
hash: e81feab45c9a
pins: [definition@0.12.4, design@0.17.4]
---

N1: start "The member clicks Cut list" [SCR-WOOD-01] → N2
N2: action "On SCR-WOOD-01, earlier, the member set Mill to for rough boards" [SCR-WOOD-01] → N3
N3: action "On SCR-WOOD-08 the member checks the list and turns on Rough sizes" [SCR-WOOD-08] → N4
N4: decision "a part has no stock?" → N10 "yes" | N5 "no"
N5: action "The member opens Lumber order and picks the grade" → N6
N6: action "The member opens Sheet layout and checks kerf and grain" → N7
N7: decision "a part does not fit a sheet?" → N11 "yes" | N8 "no"
N8: action "The member opens DLG-WOOD-03, looks over the sheets and exports the PDF" [DLG-WOOD-03] → N9
N9: end "A cut list, an order, sheet layouts and plans that match the model"
N10: end "its row is amber; the member picks one"
N11: end "it is listed in red with its size"
