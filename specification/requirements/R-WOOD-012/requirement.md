---
id: R-WOOD-012
title: Build order in an exploded view
status: active
version: 0.21.3
rev: 2
page: REQ.WOOD
slot: reqs
order: 12
source: [F-WOOD-8.C2, F-WOOD-8.AC4]
constrained_by: [A-WOOD-1, A-DOC-1, A-REND-1, A-UI-1]
design: [SCR-WOOD-04.E3, SCR-WOOD-04.E4, SCR-WOOD-04.E5, SCR-WOOD-04.S3, SCR-WOOD-04.I3, SCR-WOOD-04.A1]
requires: [R-WOOD-005]
hash: 789ad9a31bea
pins: [specification@0.21.4]
refs: [A-DOC-1, A-REND-1, A-UI-1, A-WOOD-1]
---

C1: A-WOOD-1 MUST propose a build order that begins with the part that has the most joints and adds one part per step, each joined to a part already placed, in the order the joints were made; parts without a joint to them MUST come last, bought parts among the others, and references and the screws of a joint MUST be left out.
C2: A-WOOD-1 MUST move each part away from the part that it is joined to, along the direction in which the joint comes apart, by half of the model's longest side at full explosion, and further for parts added later along the same direction so that none overlap.
C3: A-DOC-1 MUST store a changed order in the document, drop deleted parts from it, and add new parts at the end.
C4: A-WOOD-1 MUST warn about an order in which a part cannot be moved in because parts already placed block its direction, naming them; the order stays as it is.
C5: A-REND-1 MUST play the order at 1 s per step, the first part included, and jump from step to step without movement when the system asks for reduced motion.
C6: A-UI-1 MUST offer the slider, Play, Space to play and pause, the numbered list with dragging, and the left and right arrow keys for single steps, bring back the view as it was when the tool closes, and change no part's position in the model.
V1: A bookshelf plays in a possible order, an impossible one is reported, and the model is unchanged.
