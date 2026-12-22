---
id: UC-SKETCH-09
title: Share a shape between parts
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-11]
realizes: [F-SKT-11.UC-1, F-SKT-11.UC-2]
satisfies: [F-SKT-11.AC1, F-SKT-11.AC2, F-SKT-11.AC3, F-SKT-11.AC4, F-SKT-11.AC5]
persona: all
screens: [SCR-SKETCH-06, SCR-SKETCH-07, SCR-SKETCH-08]
flow: FL-SKETCH-03
source: [SRC-15#p31, SRC-18#p21, SRC-18#p22, SRC-28#p8, SRC-28#p9]
maturity: draft
hash: 37d0106e05e5
pins: [definition@0.11.2, design@0.16.15]
---

G1: Keep one shape in step across parts, or make two parts that fit each other.
P1: The shape exists in one part, or a joint connects two parts.
T1: The member selects a sketch in the Sketches panel, or selects a joint.
S1: Choose Use here ▸ Linked and place the instance on the other part's face. A chain chip shows its source (SCR-SKETCH-07).
S2: Double-click the instance to change it. The source opens with the banner "Changes affect 3 parts".
S3: Finish sketch. Every linked part rebuilds.
S4: For a join, select the joint ▸ Interface sketch, draw the shape once, and set which part adds it, which one cuts it, and the Fit (SCR-SKETCH-08).
X1: S1 — the link would loop → the card is grey and its hover text gives the reason.
X2: S2 — one part must differ → select its instance and choose Unlink; it becomes a normal copy.
X3: S1 — a sketch that others link to is deleted → the app asks, and offers Unlink all and delete.
O1: Linked parts follow the source. Two joined parts match, with the clearance on each side.
