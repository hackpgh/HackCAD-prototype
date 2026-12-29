---
id: FL-DRAW-03
title: Finish a shop drawing with holes and tolerances
status: active
version: 0.16.7
rev: 0
maturity: draft
area: DRAW
serves: [F-DRW-3, F-DRW-4, F-DRW-2]
realizes: [UC-DRAW-03]
hash: 0907b012b843
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "The member opens the sheet" [SCR-DRAW-01] → N2
N2: action "The member selects the top view and clicks Hole table" → N3
N3: decision "the view has no holes?" → N10 "yes" | N4 "no"
N4: action "The member clicks Import model dims; fits and tolerances come along" → N5
N5: action "The member checks the general tolerance in the title block" → N6
N6: action "The member selects a face and clicks Tolerance ▸ Datum, then a bore and…" → N7
N7: decision "no datum exists yet?" → N11 "yes" | N8 "no"
N8: action "The member exports the sheet" → N9
N9: end "The sheet has a hole table, callouts, finish symbols and tolerances that…"
N10: end "'No holes face this view'"
N11: end "the panel asks for a datum face first"
<!-- file: prose.md -->

<!-- no newline -->
