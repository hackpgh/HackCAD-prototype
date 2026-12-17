---
id: R-FEAT-015
title: Add draft to faces
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 15
requires: [R-HIST-005, R-FEAT-009]
source: [F-FEAT-4.AC4]
constrained_by: [A-EVAL-1, A-KERN-1, A-NAME-1, A-UI-1]
design: [SCR-MODEL-07.E6, SCR-MODEL-07.E7, SCR-MODEL-07.E8, SCR-MODEL-07.S3]
hash: 62f784e9d9c9
pins: [specification@0.10.15]
---

C1: A-EVAL-1 MUST tilt each picked face by an angle from more than 0° to 45° against the pull direction, turning it about its line in a neutral plane.
C2: A-EVAL-1 MUST take the pull direction from a picked flat face or plane and use that plane as the neutral plane unless another is picked.
C3: A-EVAL-1 MUST tilt a face so that the body gets smaller in the pull direction, and the other way round when the arrow is turned.
C4: A-EVAL-1 MUST keep all other faces in their planes and return an error that names each face that cannot be tilted.
C5: A-NAME-1 MUST keep the names of tilted faces.
V1: The slopes of all faces are measured before and after.
