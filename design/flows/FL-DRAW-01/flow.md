---
id: FL-DRAW-01
title: Make and finish a sheet
status: active
version: 0.1.0
rev: 0
maturity: draft
area: DRAW
serves: [F-DRW-1, F-DRW-2]
realizes: [UC-DRAW-01]
hash: 3dd6e46a09ee
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "New sheet" [DLG-DRAW-01] → N2
N2: decision "Does the part fit the paper?" → N4 "yes" | N3 "no"
N3: action "Pick a larger sheet" → N2
N4: action "Views, scale and title block placed" [SCR-DRAW-01] → N5
N5: decision "Are there hidden depths?" → N6 "yes" | N7 "no"
N6: action "Add a section" → N7
N7: action "Import model dims" → N8
N8: decision "Is anything missing or amber?" → N9 "yes" | N10 "no"
N9: action "Click edges to dimension or repair" → N8
N10: end "Export the sheet"
