---
id: FL-WOOD-04
title: Inlay a compass rose
status: active
version: 0.16.7
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-6]
realizes: [UC-WOOD-04]
hash: 25fefb52b4b9
pins: [definition@0.12.4, design@0.17.4]
---

N1: start "The member selects the shape and clicks Inlay" [SCR-WOOD-07] → N2
N2: action "On SCR-WOOD-07 the member sets the depth, the insert's stock and the fit" [SCR-WOOD-07] → N3
N3: decision "the shape is open?" → N8 "yes" | N4 "no"
N4: action "The member hovers the minimum inside radius and sees which bit sets it" → N5
N5: decision "a detail is finer than the bit?" → N9 "yes" | N6 "no"
N6: action "The member clicks OK; the pocket and the insert appear" → N7
N7: end "A pocket and a matching insert, both marked CNC"
N8: end "the gap is marked and OK is disabled"
N9: end "it is marked, and the member enlarges the shape or accepts the loss"
