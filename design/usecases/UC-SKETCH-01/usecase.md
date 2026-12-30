---
id: UC-SKETCH-01
title: Sketch on a face or plane and finish
status: active
version: 0.17.4
rev: 2
area: SKETCH
serves: [F-SKT-1, F-SKT-2]
realizes: [F-SKT-1.UC-1, F-SKT-1.UC-2, F-SKT-2.UC-1, F-SKT-2.UC-2]
satisfies: [F-SKT-1.AC1, F-SKT-1.AC3, F-SKT-1.AC5, F-SKT-1.AC6, F-SKT-2.AC1, F-SKT-2.AC2, F-SKT-2.AC6]
persona: all
screens: [SCR-SKETCH-01, DLG-SKETCH-01]
flow: FL-SKETCH-01
source: [SRC-15#p10 UC-01, SRC-16#p12, SRC-18#p19, SRC-20#p6]
maturity: draft
hash: e93c0df9cde8
pins: [definition@0.12.4]
refs: [DLG-SKETCH-01, SCR-SKETCH-01, SCR-SKETCH-02]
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
X5: S2 — a polygon stands the wrong way → select it and type its Angle, or click Turn, in Properties (SCR-SKETCH-02.E8, I7).
X6: S2 — several equal shapes are needed → draw one, then Sketch pattern repeats it in a row, a grid or a circle, and the copies follow it (SCR-SKETCH-01.I24, SCR-SKETCH-02.E10).
O1: The sketch is in the history, attached to the face, with its regions ready for a feature. A sketch that is not fully defined carries a blue dot.
