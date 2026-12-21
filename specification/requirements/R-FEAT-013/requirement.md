---
id: R-FEAT-013
title: Hollow a body
status: active
version: 0.19.11
rev: 1
page: REQ.FEAT
slot: reqs
order: 13
requires: [R-HIST-005, R-FEAT-009]
source: [F-FEAT-4.AC1, F-FEAT-4.AC6]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-REND-1]
design: [SCR-MODEL-07.E1, SCR-MODEL-07.E2, SCR-MODEL-07.E3, SCR-MODEL-07.E5, SCR-MODEL-07.S1, SCR-MODEL-07.S2, SCR-MODEL-07.I2]
hash: 3a9be34b0286
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-UI-1, R-HIST-010]
---

C1: A-EVAL-1 MUST hollow a body to a wall measured at right angles to each face, inwards or outwards, and remove the picked faces.
C2: A-EVAL-1 MUST make a closed hollow space when no face is picked.
C3: A-EVAL-1 MUST return an error with the thinnest place when the wall does not fit, and find the largest wall that does as in R-HIST-010.
C4: A-UI-1 MUST show, in the Shell panel while it is open, a section through the middle of the body with the wall size in it, and leave the 3D view as it was.
V1: The storage bin is hollowed and its volume and walls measured.
