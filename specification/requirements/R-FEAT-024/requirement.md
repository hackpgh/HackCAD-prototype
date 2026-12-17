---
id: R-FEAT-024
title: Cut a socket shaped like the part it holds
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 24
requires: [R-FEAT-023, R-FEAT-002]
source: [F-FEAT-8.AC1, F-FEAT-8.AC5, F-FEAT-8.C3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-05.E7]
hash: 7b29acff4100
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST cut a pocket with the outline of the picked part where it crosses the picked face, enlarged by the fit on every side, to the given depth.
C2: A-EVAL-1 MUST leave out inner holes of the part's outline, so that a hollow rail gives one open pocket, unless the member asks to keep them.
C3: A-EVAL-1 MUST place the pocket where the part is, and move and resize it with the part.
C4: A-EVAL-1 MUST keep corners of the pocket sharp for printed parts and at least as round as the tool's radius for milled ones.
C5: A-EVAL-1 MUST return an error when the part does not cross the face's plane, or the pocket leaves a wall thinner than 0.4 mm, and name the place.
V1: The rail socket of the slider is measured.
