---
id: UC-SKETCH-04
title: Take outlines and holes from another part
status: active
version: 0.8.11
rev: 1
area: SKETCH
serves: [F-SKT-6]
realizes: [F-SKT-6.UC-1, F-SKT-6.UC-2]
satisfies: [F-SKT-6.AC1, F-SKT-6.AC2, F-SKT-6.AC3, F-SKT-6.AC4]
persona: all
screens: [SCR-SKETCH-01, DLG-SKETCH-04]
flow: FL-SKETCH-05
source: [SRC-18#p18, SRC-22#p6, SRC-27#p6, SRC-27#p8]
maturity: draft
hash: b9017299b6de
pins: [definition@0.10.2, design@0.15.11]
refs: [DLG-SKETCH-04]
---

G1: Put a bought part's real outline and holes into the open sketch.
P1: A sketch is open and the other part is in the project.
T1: The member clicks Project on the sketch toolbar.
S1: Hover the other part. Edges and faces that can be projected highlight; click the ones needed.
S2: Each clicked edge appears in the sketch in dashed blue with a link mark.
S3: Or choose Project ▸ From part, click the part, and tick features by name (DLG-SKETCH-04).
S4: Dimension or constrain new geometry to the projected lines. Press Esc to end Project.
X1: S3 — the part has no named features → the list says so and points back to clicking edges.
X2: S2 — the source is later deleted → the projected lines stay, drawn grey with a broken-link mark, and the hint bar names them.
O1: The sketch holds linked reference geometry that follows the source part.
