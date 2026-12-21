---
id: UC-SKETCH-05
title: Round corners in groups
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-7]
realizes: [F-SKT-7.UC-1]
satisfies: [F-SKT-7.AC1, F-SKT-7.AC2, F-SKT-7.AC3, F-SKT-7.AC4, F-SKT-7.AC6]
persona: all
screens: [SCR-SKETCH-03]
source: [SRC-18#p14, SRC-18#p15, SRC-18#p16]
maturity: draft
hash: 3c7a06f694a8
pins: [definition@0.5.1, design@0.10.8]
---

G1: Give a handheld case outline 12 mm top corners, 30 mm grip corners and one tighter corner.
P1: A 240 × 105 rectangle is drawn and locked to the origin.
T1: The member selects the rectangle; the Corners panel opens on the right (SCR-SKETCH-03).
S1: Choose All the same and type =r_corner; give it 12 when asked. All four corners round and show A.
S2: Choose Top / bottom. The bottom pair becomes group B at the same value.
S3: In group B's field type =r_grip and give it 30. The bottom corners grow; the top ones do not move.
S4: Click the top-right corner's button and choose Own value, or Alt-click it. It becomes group C; type 4.
S5: To link corners again, Shift-click two corner buttons and choose Make equal, or drag a button onto another group's letter.
X1: S3 — the value is too large for its side → the corners and the side turn red and the card offers "Largest that fits: 52.5".
O1: Three groups exist: A r_corner = 12, B r_grip = 30, C 4. The constraint list shows one line per group.
<!-- file: prose.md -->
The steps are those of the worked example in the reference guide, with the same numbers.
