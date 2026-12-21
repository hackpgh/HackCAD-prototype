---
id: UC-MOTION-04
title: Design a linkage and mirror it
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
persona: [all]
serves: [F-MOT-3]
realizes: [F-MOT-3.UC-1, F-MOT-3.UC-2, F-MOT-3.UC-3, F-MOT-3.UC-4]
satisfies: [F-MOT-3.AC1, F-MOT-3.AC2, F-MOT-3.AC3, F-MOT-3.AC4, F-MOT-3.AC5, F-MOT-3.AC6]
screens: [DLG-MOTION-03, DLG-MOTION-04, DLG-MOTION-05, DLG-MOTION-01]
source: [SRC-24#p14, SRC-24#p15, SRC-24#p17, SRC-15#p21]
hash: ad0cbd159daa
pins: [definition@0.3.0, design@0.4.8]
---

G1: Find lengths that give the motion, make the bars, and copy the mechanism to the other side.
P1: The Motion tool set is on and a sketch is open.
T1: The member clicks Linkage in the Motion group.
S1: The member clicks the two fixed pivots and types the lengths (DLG-MOTION-03).
S2: The Check row reads "Crank-rocker · crank turns fully · rocker swings 43°".
S3: The member finishes the sketch and clicks Make links with thickness, width and pin size (DLG-MOTION-04).
S4: After joints and a motor are added, the member selects the mechanism and clicks Mirror mechanism (DLG-MOTION-05).
X1: S2 — the lengths do not close → "These bars cannot meet: the ground is longer than the other three together".
X2: S2 — the member knows the swing but not the lengths → Suggest takes the angle and proposes a rocker length to accept.
X3: S4 — the mirrored crank cannot sit on the same shaft → Shared input is turned off, with the reason, and a separate drive is offered.
X4: S1 — the member needs a cam, bevel pair or worm → Gear ▸ Cam, Bevel pair or Worm opens its own panel.
O1: The linkage, its bars and the mirrored mechanism are stored and linked to the first side.
<!-- file: prose.md -->
Follows the flying toaster tutorial, steps 13 to 16.
