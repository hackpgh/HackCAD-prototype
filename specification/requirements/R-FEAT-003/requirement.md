---
id: R-FEAT-003
title: Push or pull a face and record it as a step
status: active
version: 0.10.35
rev: 1
page: REQ.FEAT
slot: reqs
order: 3
requires: [R-FEAT-002]
source: [F-FEAT-1.AC2, F-FEAT-1.AC8]
constrained_by: [A-EVAL-1, A-KERN-1, A-DOC-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-05.E8, SCR-MODEL-05.I1, SCR-MODEL-05.I4]
hash: 9c7bb3582bb6
pins: [specification@0.19.16]
refs: [A-DOC-1, A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST move one or more picked faces along their outward normal by a signed distance, so that neighbouring faces extend or shrink to meet them.
C2: A-EVAL-1 MUST change the radius by the distance when the picked face is a cylinder.
C3: A-DOC-1 MUST record every push or pull as its own step with its distance, also when it is repeated on the same face.
C4: A-DOC-1 MUST NOT change the sketch or the step that made the face.
C5: A-EVAL-1 MUST return an error when a face would pass the opposite side of the body or vanish.
C6: A-UI-1 MUST start Push-pull with E on a selected face, and make the distance a parameter with =name or Make parameter in the field.
V1: A face is pushed, the original sketch is changed, and both effects are present.
