---
id: UC-MOTION-03
title: Test and tune a mechanism
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
persona: [all]
serves: [F-MOT-2]
realizes: [F-MOT-2.UC-1, F-MOT-2.UC-2, F-MOT-2.UC-3]
satisfies: [F-MOT-2.AC1, F-MOT-2.AC2, F-MOT-2.AC3, F-MOT-2.AC4, F-MOT-2.AC5]
screens: [SCR-MOTION-01]
source: [SRC-27#p22, SRC-24#p18, SRC-16#p17, SRC-15#p28]
hash: 029cf45d3420
pins: [definition@0.3.0, design@0.4.8]
---

G1: See the whole movement, find clashes, and tune it.
P1: At least one joint can move.
T1: The member clicks Motion in the Assembly workspace.
S1: The member clicks Test full travel; each joint runs to both limits, then all together (SCR-MOTION-01).
S2: The panel lists collisions and tight clearances.
S3: The member chooses One turn of motor and Plot ▸ Rocker angle, then drags the scrubber.
S4: The member changes rocker_l in Parameters and clicks Run again.
X1: S1 — a joint has no limits → it is run through one turn if it is revolute, and left out with a note if it slides.
X2: S2 — a collision is found → playback stops at the first contact and both parts are outlined in red.
X3: S4 — the mechanism can no longer move → the study says at which angle it stops.
X4: S1 — the case has buttons → Press buttons checks each cap against its switch.
O1: The study is stored and can be run again; its result shows the values that it was run with.
<!-- file: prose.md -->
Members never set keyframes unless they open Custom.
