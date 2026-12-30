---
id: UC-SKETCH-08
title: Reuse a sketch, as a copy or as a reference
status: active
version: 0.17.1
rev: 1
area: SKETCH
serves: [F-SKT-10]
realizes: [F-SKT-10.UC-1, F-SKT-10.UC-2]
satisfies: [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-10.AC3, F-SKT-10.AC4, F-SKT-10.AC5]
persona: all
screens: [SCR-SKETCH-06, DLG-SKETCH-05, SCR-SKETCH-01]
flow: FL-SKETCH-03
source: [SRC-15#p30, SRC-15#p33, SRC-16#p7, SRC-16#p30, SRC-18#p21, SRC-18#p22]
maturity: draft
hash: cc41388cd020
pins: [definition@0.12.4, design@0.17.4]
refs: [DLG-SKETCH-05, SCR-SKETCH-06]
---

G1: Find an earlier sketch and either copy it to a new place or line up with it.
P1: The project has at least two sketches.
T1: The member opens the Sketches panel beside the model tree (SCR-SKETCH-06).
S1: Filter by part or tag, and pick the card by its picture.
S2: With no sketch open, choose Use here ▸ Copy and click a face. The copy follows the pointer by its anchor: the centre of the outline, a circle's centre, a point or the origin, chosen in the hint row.
S3: Turn the copy in 90° steps or mirror it, and click where it goes, or press Enter.
S4: With a sketch open, drag the card onto the canvas. A chooser shows Add to this sketch and Show as reference, with a preview of each (DLG-SKETCH-05).
S5: Choose Show as reference. The lines appear in violet dashes with REF labels, and new geometry snaps and constrains to them.
X1: S4 — Esc on the chooser → nothing is added.
X2: S5 — the reference is needed as real lines → right-click it and choose Copy into sketch.
X3: S4 — the member chooses Add to this sketch → the lines become ordinary lines of the open sketch.
O1: Either an independent copy is on the chosen face, or the open sketch is constrained to a reference that is not part of it.
