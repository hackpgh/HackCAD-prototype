---
id: R-FEAT-019
title: Mirror a step or body and keep it linked
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 19
requires: [R-HIST-004, R-FEAT-009]
source: [F-FEAT-6.AC3, F-FEAT-6.AC5, F-FEAT-6.C4, F-FEAT-6.C5]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1, M-PART-1, A-DOC-1]
design: [SCR-MODEL-11.E8, SCR-MODEL-11.E9, SCR-MODEL-11.E12]
hash: 6d9f52a455be
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST mirror picked steps, bodies or a whole part about a plane, a flat face, or the middle plane of a part.
C2: A-EVAL-1 MUST compute a part's middle plane from its current bounding box in the chosen direction, and move the copy when the plane moves.
C3: A-EVAL-1 MUST make an exact mirror image and change nothing else.
C4: A-EVAL-1 MUST rebuild a linked copy after every change of its original; linked MUST be the default.
C5: A-DOC-1 MUST turn the copy into an independent body with its present shape when Keep linked is switched off.
C6: A-UI-1 MUST show the tooltip "Makes a matching copy on the other side" for Mirror.
V1: A motor end is mirrored about a rail, and the rail is lengthened.
