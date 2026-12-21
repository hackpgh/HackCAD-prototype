---
id: R-FEAT-019
title: Mirror a step or body and keep it linked
status: active
version: 0.14.5
rev: 1
page: REQ.FEAT
slot: reqs
order: 19
requires: [R-HIST-004, R-FEAT-009]
source: [F-FEAT-6.AC3, F-FEAT-6.AC5, F-FEAT-6.C4, F-FEAT-6.C5]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1, M-PART-1, A-DOC-1]
design: [SCR-MODEL-11.E8, SCR-MODEL-11.E9, SCR-MODEL-11.E12]
hash: bcfc6edd7dea
pins: [specification@0.19.16]
refs: [A-DOC-1, A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST mirror picked steps, bodies or a whole part about a plane of the project at an offset, a flat face, or the middle plane of a body.
C2: A-EVAL-1 MUST compute a body's middle plane from its current bounding box across the chosen axis, and move the copy when the plane moves.
C3: A-EVAL-1 MUST make an exact mirror image and change nothing else.
C4: A-EVAL-1 MUST rebuild a linked copy after every change of its original; linked MUST be the default.
C5: A-DOC-1 MUST turn the copy into an independent body with its present shape when Keep linked is switched off.
C6: A-UI-1 MUST describe Mirror as "Makes a matching copy on the other side" where tools are searched, and as "Copy to the other side" on the help card of its toolbar button.
V1: A motor end is mirrored about a rail, and the rail is lengthened.
