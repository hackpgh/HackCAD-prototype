---
id: UC-SKETCH-08
title: Reuse a sketch, as a copy or as a reference
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-10]
realizes: [F-SKT-10.UC-1, F-SKT-10.UC-2]
satisfies: [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-10.AC3, F-SKT-10.AC4, F-SKT-10.AC5]
persona: all
screens: [SCR-SKETCH-06, DLG-SKETCH-05, SCR-SKETCH-01]
flow: FL-SKETCH-03
source: [SRC-15#p30, SRC-15#p33, SRC-16#p7, SRC-16#p30, SRC-18#p21, SRC-18#p22]
maturity: draft
hash: 99e2c4606ffb
pins: [definition@0.11.2, design@0.16.15]
---

G1: Find an earlier sketch and either copy it to a new place or line up with it.
P1: The project has at least two sketches.
T1: The member opens the Sketches panel beside the model tree (SCR-SKETCH-06).
S1: Filter by part or tag, and pick the card by its picture.
S2: With no sketch open, choose Use here ▸ Copy, pick a face, then pick an anchor: the origin, a named point or a centre.
S3: Drag the copy into place, press the rotate button for a 90° step, or mirror it. Press Enter.
S4: With a sketch open, drag the card onto the canvas. A chooser shows Add to this sketch and Show as reference, with a preview of each (DLG-SKETCH-05).
S5: Choose Show as reference. The lines appear in violet dashes with REF labels, and new geometry snaps and constrains to them.
X1: S4 — Esc on the chooser → nothing is added.
X2: S5 — the reference is needed as real lines → right-click it and choose Copy into sketch.
X3: S4 — the member chooses Add to this sketch → the lines become ordinary lines of the open sketch.
O1: Either an independent copy is on the chosen face, or the open sketch is constrained to a reference that is not part of it.
<!-- file: prose.md -->
A copy is for starting from a shape; a reference is for lining up with one. The app always asks which is meant.
