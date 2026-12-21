---
id: FL-MODEL-08
title: Repeat, mirror and combine
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-FEAT-6]
realizes: [UC-MODEL-09]
hash: d32aff17d4ae
pins: [definition@0.11.1]
---

N1: start "The member selects it and clicks Pattern or Mirror" [SCR-MODEL-11] → N2
N2: action "The member chooses Linear, Circular or Along path and types the counts and…" [SCR-MODEL-11] → N3
N3: decision "the copies should fill the space?" → N9 "yes" | N4 "no"
N4: action "The member ticks 'Merge into one body' if the copies belong together, and…" → N5
N5: action "For Mirror, the member picks a plane or a part's 'Mid-plane'; 'Keep linked'…" → N6
N6: decision "the copy is a motor mount that should hold an idler?" → N10 "yes" | N7 "no"
N7: decision "the plane lies inside the body and Merge is on?" → N11 "yes" | N8 "no"
N8: end "One step holds the copies; changing the original changes them"
N9: end "Spacing 'Fit evenly'"
N10: end "right-click the copy ▸ 'Make this an idler end'"
N11: end "the result is one symmetrical body"
