---
id: FL-MOTION-04
title: Design a linkage and mirror it
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MOTION
serves: [F-MOT-3]
realizes: [UC-MOTION-04]
hash: d3eea370cd54
pins: [definition@0.11.1]
---

N1: start "The member clicks Linkage in the Motion group" [DLG-MOTION-03] → N2
N2: action "The member clicks the two fixed pivots and types the lengths (DLG-MOTION-03)" [DLG-MOTION-03] → N3
N3: decision "the member needs a cam, bevel pair or worm?" → N11 "yes" | N4 "no"
N4: action "The Check row reads 'Crank-rocker · crank turns fully · rocker swings 43°'" → N5
N5: decision "the lengths do not close?" → N12 "yes" | N6 "no"
N6: decision "the member knows the swing but not the lengths?" → N13 "yes" | N7 "no"
N7: action "The member finishes the sketch and clicks Make links with thickness, width…" [DLG-MOTION-04] → N8
N8: action "After joints and a motor are added, the member selects the mechanism and…" [DLG-MOTION-05] → N9
N9: decision "the mirrored crank cannot sit on the same shaft?" → N14 "yes" | N10 "no"
N10: end "The linkage, its bars and the mirrored mechanism are stored and linked to the…"
N11: end "Gear ▸ Cam, Bevel pair or Worm opens its own panel"
N12: end "'These bars cannot meet: the ground is longer than the other three together'"
N13: end "Suggest takes the angle and proposes a rocker length to accept"
N14: end "Shared input is turned off, with the reason, and a separate drive is offered"
