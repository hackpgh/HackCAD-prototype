---
id: R-SKT-018
title: Rule marks beside the geometry can be filtered and hidden
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 18
source: [F-SKT-3.C5, F-SKT-3.AC6]
constrained_by: [A-DOC-1, A-REND-1, A-UI-1]
requires: [R-SKT-017]
design: [SCR-SKETCH-01.E5, SCR-SKETCH-01.E6, SCR-SKETCH-02.E4]
hash: 42d9ac0fa488
pins: [specification@0.10.28]
---

C1: A-REND-1 MUST draw one glyph per constraint beside its geometry: ● coincident, — horizontal, | vertical, ∥ parallel, ⊥ perpendicular, ◠ tangent, = equal, ↔ symmetric, △ midpoint, ◎ concentric, ═ collinear, • on curve and 🔒 lock.
C2: A-UI-1 MUST give the items of one equal set the same letter beside the = glyph, such as =A.
C3: A-UI-1 MUST highlight everything a rule ties together when its glyph is hovered, select the rule when it is clicked, and remove the rule on Delete.
C4: A-UI-1 MUST offer Show all, Show dimensions and Show none in the hint bar, where Show dimensions hides the glyphs only and Show none hides the glyphs and the dimensions.
C5: A-UI-1 MUST hide or show one rule's glyph with the eye button of its row, and keep the rule in force.
C6: A-DOC-1 MUST store hidden glyphs with the sketch.
C7: A-REND-1 MUST show the glyphs of a conflict whatever the filter says.
C8: A-UI-1 MUST store the filter per member, and not in the project.
V1: The visible glyph items are counted for each filter, and the sketch is solved with them hidden.
