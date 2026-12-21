---
id: UC-MODEL-01
title: Sketch on a face and push or pull it
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-1, F-FEAT-2]
realizes: [F-FEAT-1.UC-1, F-FEAT-2.UC-1]
satisfies: [F-FEAT-1.AC1, F-FEAT-1.AC2, F-FEAT-1.AC3, F-FEAT-2.AC1, F-FEAT-2.AC2, F-FEAT-2.AC3, F-FEAT-2.AC5]
screens: [SCR-MODEL-05, SCR-MODEL-02]
flow: FL-MODEL-01
source: [SRC-15#p10 UC-01, SRC-16#p12, SRC-20#p9]
hash: 872354eaa522
pins: [definition@0.10.2, design@0.15.10]
---

G1: Turn a flat region or a face into a solid, a pocket or a thicker part of an exact size.
P1: A project is open in the Model tab and has a plane or a body to sketch on.
T1: The member clicks a face or a closed region.
S1: The member hovers a face, which highlights, and clicks it; the toolbar narrows to Sketch, Push-pull, Fillet and Hole.
S2: The member presses S, draws a closed shape with typed sizes, and presses Finish sketch; closed regions shade.
S3: The member clicks a region and presses E; the Extrude panel (SCR-MODEL-05) opens with an arrow on the region.
S4: The member drags the arrow or types a value; a dashed translucent ghost follows and the value floats beside the pointer.
S5: The member presses Enter; the step appears in the History bar (SCR-MODEL-02) and stays selected.
X1: S1 — the face is curved → HackCAD offers a tangent plane at the clicked point.
X2: S3 — the same region exists again → "Select the matching one too?" with Yes and No.
X3: S3 — the member clicks a solid face instead of a region → Push-pull moves that face and records a step.
X4: S4 — the drag goes into the body → the ghost becomes a cut and the value shows a cut icon.
X5: S4 — the value cannot be built → red ghost with a one-line reason; Enter does nothing.
X6: S5 — Esc instead of Enter → the tool closes and nothing has changed.
O1: One step is added to the history, and its value can be edited or turned into a parameter.
