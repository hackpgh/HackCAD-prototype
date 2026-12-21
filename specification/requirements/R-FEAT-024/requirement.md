---
id: R-FEAT-024
title: Cut a socket shaped like the part it holds
status: active
version: 0.19.13
rev: 1
page: REQ.FEAT
slot: reqs
order: 24
requires: [R-FEAT-023, R-FEAT-002]
source: [F-FEAT-8.AC1, F-FEAT-8.AC5, F-FEAT-8.C3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-05.E7]
hash: b3f23de0ce50
pins: [specification@0.19.16]
refs: [A-EVAL-1]
---

C1: A-EVAL-1 MUST cut a pocket with the outline of the picked part, a body made before the socket in the same part or an earlier one, where it crosses the picked face, enlarged by the fit on every side, to the given depth (the Distance of Extrude, shown as Depth).
C2: A-EVAL-1 MUST leave out inner holes of the part's outline, so that a hollow rail gives one open pocket, unless the member asks to keep them.
C3: A-EVAL-1 MUST place the pocket where the part is, and move and resize it with the part.
C4: A-EVAL-1 MUST keep corners of the pocket sharp for printed parts, and for milled ones (a machining project whose machine names a tool) cut a relief into each inner corner of the pocket, a circle of the tool's radius reaching 0.01 mm past the corner, so that a square part clears it.
C5: A-EVAL-1 MUST refuse the socket when the part does not cross the face's plane ("The part does not reach this face."), or when the pocket leaves a wall thinner than 0.4 mm, naming the place and the wall ("The wall at (x, y, z) is 0.2 mm; …").
V1: The rail socket of the slider is measured.
