---
id: FL-SKETCH-06
title: Round corners in groups
status: active
version: 0.16.7
rev: 0
maturity: draft
area: SKETCH
serves: [F-SKT-7]
realizes: [UC-SKETCH-05]
hash: f60d508700da
pins: [definition@0.11.1]
---

N1: start "The member selects the rectangle; the Corners panel opens on the right…" [SCR-SKETCH-03] → N2
N2: action "Choose All the same and type =r_corner; give it 12 when asked. All four…" → N3
N3: action "Choose Top / bottom. The bottom pair becomes group B at the same value" → N4
N4: action "In group B's field type =r_grip and give it 30. The bottom corners grow; the…" → N5
N5: decision "the value is too large for its side?" → N9 "yes" | N6 "no"
N6: action "Click the top-right corner's button and choose Own value, or Alt-click it. It…" → N7
N7: action "To link corners again, Shift-click two corner buttons and choose Make equal…" → N8
N8: end "Three groups exist: A r_corner = 12, B r_grip = 30, C 4. The constraint list…"
N9: end "the corners and the side turn red and the card offers 'Largest that fits…"
