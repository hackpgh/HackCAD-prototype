---
id: R-SKT-038
title: The Sketches panel lists every sketch
status: active
version: 0.20.12
rev: 3
page: REQ.SKT
slot: reqs
order: 38
source: [SRC-41, F-APP-6.AC6, F-SKT-10.C1, F-SKT-10.AC1]
constrained_by: [A-DOC-1, A-REND-1, A-UI-1]
design: [SCR-SKETCH-06.E1, SCR-SKETCH-06.E2, SCR-SKETCH-06.E3, SCR-SKETCH-06.S1, SCR-SKETCH-06.S2, SCR-SKETCH-06.I2, SCR-SKETCH-06.I4]
hash: 9b2f5b38175a
pins: [specification@0.20.9]
refs: [A-DOC-1, A-REND-1, A-UI-1, R-APP-028]
---

C1: A-UI-1 MUST list every sketch of the project in a Sketches tab beside the model tree, with a thumbnail, its name, its part and its use count.
C2: A-DOC-1 MUST count as uses of a sketch the features built from it, its linked instances and its reference overlays.
C3: A-UI-1 MUST filter the list by part, by tag, and by used or not used, where several filters must all match.
C4: A-DOC-1 MUST let the member give a sketch tags.
C5: A-REND-1 MUST draw each thumbnail as the sketch seen straight on, 160 × 110 px, and redraw it only after the sketch has changed.
C6: A-UI-1 MUST open a sketch for editing on Enter on its card and on Edit sketch in its right-click menu, and rename it on a double-click of its name as R-APP-028 says.
C7: A-UI-1 MUST show "No sketches yet · Click a face and press S to draw one" in a project without sketches, and "No sketch matches" with Clear filters when the filters leave nothing.
V1: In a project of five sketches in two parts, the cards, the counts and each filter's result are read.
