---
id: FL-MOTION-03
title: Test and tune a mechanism
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MOTION
serves: [F-MOT-2]
realizes: [UC-MOTION-03]
hash: 8a1e9b1ec803
pins: [definition@0.11.1]
---

N1: start "The member clicks Motion in the Assembly workspace" [SCR-MOTION-01] → N2
N2: action "The member clicks Test full travel; each joint runs to both limits, then all…" [SCR-MOTION-01] → N3
N3: decision "a joint has no limits?" → N11 "yes" | N4 "no"
N4: decision "the case has buttons?" → N12 "yes" | N5 "no"
N5: action "The panel lists collisions and tight clearances" → N6
N6: decision "a collision is found?" → N13 "yes" | N7 "no"
N7: action "The member chooses One turn of motor and Plot ▸ Rocker angle, then drags the…" → N8
N8: action "The member changes rocker_l in Parameters and clicks Run again" → N9
N9: decision "the mechanism can no longer move?" → N14 "yes" | N10 "no"
N10: end "The study is stored and can be run again; its result shows the values that it…"
N11: end "it is run through one turn if it is revolute, and left out with a note if it…"
N12: end "Press buttons checks each cap against its switch"
N13: end "playback stops at the first contact and both parts are outlined in red"
N14: end "the study says at which angle it stops"
