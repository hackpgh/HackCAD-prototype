---
id: UC-SKETCH-10
title: Measure a sketch from a point of my own
status: active
version: 0.16.7
rev: 2
maturity: draft
area: SKETCH
serves: [F-SKT-12, F-SKT-1 (S1)]
realizes: [F-SKT-12.UC-1]
satisfies: [F-SKT-12.AC1, F-SKT-12.AC2, F-SKT-12.AC3, F-SKT-12.AC4, F-SKT-12.AC5, F-SKT-12.AC6, F-SKT-1.AC11]
persona: all
screens: [SCR-SKETCH-01, DLG-SKETCH-06]
flow: FL-SKETCH-08
source: [SRC-43]
hash: 9013c76669a5
pins: [definition@0.12.1, design@0.17.1]
refs: [DLG-SKETCH-06, SCR-SKETCH-01]
---

G1: Read and place things in a sketch from the point where the plan puts zero.
P1: A sketch is open, with a shape drawn.
T1: The member wants the corner of the plan to be zero.
S1: Read the labels along the bottom and left edges; they give the coordinate of the grid lines from the plane's 0,0, and the axes stay in view (SCR-SKETCH-01).
S2: Right-click the corner ▸ Set origin here. The mark moves to the corner, the labels read 0 there, and nothing in the sketch moves.
S3: To type the place instead, right-click ▸ Set origin…, type X and Y, press Enter (DLG-SKETCH-06).
S4: Take Dimension, click a point and then the origin mark, and place the label; it reads the distance from the corner.
S5: To go back, right-click the mark ▸ Reset origin.
X1: S3 — a field holds something that is not a number → the field says why and the origin stays.
X2: S2 — the sketch has rules made to the old origin, such as Lock position → they keep their point and the sketch does not move.
O1: The sketch counts from the chosen point, and keeps it when the project is saved, opened or rebuilt.
