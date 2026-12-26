---
id: UC-SKETCH-01
title: Sketch on a face or plane and finish
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-1, F-SKT-2]
realizes: [F-SKT-1.UC-1, F-SKT-1.UC-2, F-SKT-2.UC-1, F-SKT-2.UC-2]
satisfies: [F-SKT-1.AC1, F-SKT-1.AC3, F-SKT-1.AC5, F-SKT-1.AC6, F-SKT-2.AC1, F-SKT-2.AC2, F-SKT-2.AC6]
persona: all
screens: [SCR-SKETCH-01, DLG-SKETCH-01]
flow: FL-SKETCH-01
source: [SRC-15#p10 UC-01, SRC-16#p12, SRC-18#p19, SRC-20#p6]
maturity: draft
hash: 63de61dc971a
pins: [definition@0.11.1, design@0.16.6]
---

G1: Draw a closed outline where it belongs on the model and leave it ready to be made solid.
P1: A project is open in the Model workspace.
T1: The member hovers a face or plane, which highlights, and clicks it.
S1: Press S, or click Sketch. The camera turns to look straight at the face, a grid appears in project units, and the sketch toolbar replaces the Model toolbar (SCR-SKETCH-01).
S2: Click a drawing tool and place the shape. Its sizes appear as it is drawn; type a value and press Tab for the next one.
S3: Obvious rules are added while drawing, each with a small glyph. The closed region shades.
S4: Click Finish sketch, or press Enter. The camera returns to the 3D view.
X1: S1 — the face is too small or faces away → DLG-SKETCH-01 offers Sketch on a plane through this.
X2: S1 — the face is curved → DLG-SKETCH-01 offers a tangent plane at the clicked point, or a projected sketch.
X3: S3 — the outline crosses itself → no region shades and the hint bar names the crossing.
X4: S2 — Alt is held while drawing → the shape is drawn without automatic rules.
O1: The sketch is in the history, attached to the face, with its regions ready for a feature. A sketch that is not fully defined carries a blue dot.
<!-- file: prose.md -->
This is the first half of the core loop in SRC-15 UC-01; pushing the region into a solid belongs to the MODEL area.
