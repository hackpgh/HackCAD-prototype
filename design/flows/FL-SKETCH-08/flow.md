---
id: FL-SKETCH-08
title: Measure a sketch from a point of my own
status: active
version: 0.16.7
rev: 0
maturity: draft
area: SKETCH
serves: [F-SKT-12, F-SKT-1 (S1)]
realizes: [UC-SKETCH-10]
hash: 5abe095014ce
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "The member wants the corner of the plan to be zero" [SCR-SKETCH-01] → N2
N2: action "Read the labels along the bottom and left edges; they give the coordinate of…" [SCR-SKETCH-01] → N3
N3: action "Right-click the corner ▸ Set origin here. The mark moves to the corner, the…" → N4
N4: decision "the sketch has rules made to the old origin, such as Lock position?" → N10 "yes" | N5 "no"
N5: action "To type the place instead, right-click ▸ Set origin…, type X and Y, press…" [DLG-SKETCH-06] → N6
N6: decision "a field holds something that is not a number?" → N11 "yes" | N7 "no"
N7: action "Take Dimension, click a point and then the origin mark, and place the label…" → N8
N8: action "To go back, right-click the mark ▸ Reset origin" → N9
N9: end "The sketch counts from the chosen point, and keeps it when the project is…"
N10: end "they keep their point and the sketch does not move"
N11: end "the field says why and the origin stays"
